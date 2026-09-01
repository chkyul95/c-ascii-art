#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_RESIZE_IMPLEMENTATION
#include "stb_image_resize2.h"

#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
	unsigned char *image;
	int width;
	int height;
	int channels;
} Image;

constexpr char ASCII_CHARS[] = "$@B%8&WM#*oahkbdpqwmZO0QLCJUYXzcvunxrjft/\\|()1{}[]?-_+~<>i!lI;:,\"^`'.";
constexpr int ASCII_CHARS_COUNT = sizeof(ASCII_CHARS) - 1;

FILE* portable_fopen(const char *path, const char *mode) {
#ifdef _WIN32
	size_t path_size = strlen(path) + 1;
	wchar_t *wPath = calloc(path_size, sizeof(wchar_t));
	if (!wPath) {
		return nullptr;
	}
	mbstowcs(wPath, path, path_size);
	
	size_t mode_size = strlen(mode) + 1;
	wchar_t *wMode = malloc(mode_size * sizeof(wchar_t));
	
	if (wMode == nullptr) {
		free(wPath);
		return nullptr;
	}
	mbstowcs(wMode, mode, mode_size);
	
	FILE *fp = _wfopen(wPath, wMode);
	free(wPath);
	free(wMode);
	return fp;
#else
	return fopen(path, mode);
#endif
}

Image* ResizeImage(const Image* image, int new_width) {
	double ratio = (double)image->height / (double)image->width / 1.65;
	int new_height = (int)((double)new_width * ratio);
	
	Image *resized_image = malloc(sizeof(Image));
	if (!resized_image) return nullptr;
	
	resized_image->image = malloc((size_t)(new_width * new_height * image->channels));
	if (!resized_image->image) {
		free(resized_image);
		return nullptr;
	}
	
	stbir_pixel_layout layout;
	if (image->channels == 3) {
		layout = STBIR_RGB;
	} else if (image->channels == 4) {
		layout = STBIR_RGBA;
	} else {
		layout = STBIR_1CHANNEL;
	}
	
	stbir_resize_uint8_linear(
		image->image, image->width, image->height, 0,
		resized_image->image, new_width, new_height, 0,
		layout
	);
	
	resized_image->width = new_width;
	resized_image->height = new_height;
	resized_image->channels = image->channels;
	
	return resized_image;
}

int Grayify(Image *image, int *luminance_data, int arraySize) {
	if (arraySize < image->width * image->height) return 1;
	
	int arr_idx = 0;
	
	for (int y = 0; y < image->height; ++y) {
		for (int x = 0; x < image->width; ++x) {
			int idx = (y * image->width + x) * image->channels;
			int L;
			if (image->channels >= 3) {
				L = (int)((double)image->image[idx] * 0.299 + (double)image->image[idx+1] * 0.587 + (double)image->image[idx+2] * 0.114);
			} else {
				L = image->image[idx];
			}
			luminance_data[arr_idx++] = L;
		}
	}
	
	return 0;
}

int PixelsToAscii(const int *pixels, char* characters, int pixelsSize, int strSize) {
	if (strSize < pixelsSize) return 1;
	
	for (int i = 0; i < pixelsSize; ++i) {
		int char_idx = (int)((double)pixels[i] / 256.0 * ASCII_CHARS_COUNT);
		if (char_idx >= ASCII_CHARS_COUNT) char_idx = ASCII_CHARS_COUNT - 1;
		*characters++ = ASCII_CHARS[char_idx];
	}
	
	return 0;
}

int GenerateAscii(const Image *image, int new_width) {
	int error = 0;
	
	Image *resized_image = nullptr;
	int *gray = nullptr;
	char *new_image_data = nullptr;
	char *ascii_image = nullptr;
	
	resized_image = ResizeImage(image, new_width);
	if (resized_image == nullptr) {
		error = 1;
		goto cleanup;
	}
	int total_pixels = resized_image->width * resized_image->height;
	gray = malloc((size_t)total_pixels * sizeof(int));
	if (!gray) {
		error = 1;
		goto cleanup;
	}
	if (Grayify(resized_image, gray, total_pixels) != 0) {
		error = 1;
		goto cleanup;
	}
	
	new_image_data = malloc((size_t)total_pixels + 1);
	if (!new_image_data) {
		error = 1;
		goto cleanup;
	}
	
	PixelsToAscii(gray, new_image_data, total_pixels, total_pixels + 1);
	
	ascii_image = malloc((size_t)total_pixels + (size_t)resized_image->height + 1);
	if (!ascii_image) {
		error = 1;
		goto cleanup;
	}
	
	int idx = 0;
	for (int i = 0; i < total_pixels; ++i) {
		ascii_image[idx++] = new_image_data[i];
		if ((i + 1) % resized_image->width == 0) {
			ascii_image[idx++] = '\n';
		}
	}
	ascii_image[idx] = '\0';
	
	printf("%s\n", ascii_image);
	
cleanup:
	if (ascii_image) free(ascii_image);
	if (new_image_data) free(new_image_data);
	if (gray) free(gray);
	if (resized_image) {
		if (resized_image->image) free(resized_image->image);
		free(resized_image);
	}
	
	return error;
}


int main(int argc, char* argv[]) {
	setlocale(LC_ALL, "");
	
	int exit_code = 0;
	
	char *path = nullptr;
	FILE *fp = nullptr;
	char *buffer = nullptr;
	
	size_t buffer_size = 32768;
	
	bool isPathAllocated = false;
	if (argc == 1) {
		path = calloc(buffer_size, sizeof(char));
		if (!path) {
			printf("Out of Memory: Cannot allocate %zu bytes.\n", buffer_size);
			goto exit;
		}
		isPathAllocated = true;
		
		printf("Image File Path: ");
		if (fgets(path, (int)buffer_size, stdin) == nullptr) {
			printf("Cannot read input.\n");
			goto exit;
		}
		
		path[strcspn(path, "\r\n")] = '\0';
		
		if (strlen(path) >= buffer_size - 1) {
			printf("The input is too long.\n");
			goto exit;
		}
	} else if (argc == 2) {
		path = argv[1];
	} else {
		printf("Usage:\n");
		printf("- %s\n", argv[0]);
		printf("- %s <src_file>\n", argv[0]);
		return 1;
	}
	
	fp = portable_fopen(path, "rb");
	
	if (!fp) {
		exit_code = 1;
		printf("Failed to open file.\n");
		goto exit;
	}
	
	fseek(fp, 0L, SEEK_END);
	// long buf_size = ftell(fp);
	rewind(fp);
	/*
	buffer = malloc(buf_size);
	if (!buffer) {
		exit_code = 1;
		printf("Out of Memory: Cannot allocate %zu bytes.\n", buf_size);
		goto exit;
	}
	
	size_t bytes_read = fread(buffer, sizeof(char), buf_size, fp);
	if (bytes_read != (size_t)buf_size) {
		printf("Warning: Only read %zu of %ld bytes\n", bytes_read, buf_size);
	}
	
	fclose(fp);
	fp = nullptr;
	
	rewind(fp);
	
	*/
	
	Image image;
	// image.image = stbi_load_from_memory(buffer, buf_size, &image.width, &image.height, &image.channels, 0);
	image.image = stbi_load_from_file(fp, &image.width, &image.height, &image.channels, 0);
	
	if (!image.image) {
		printf("Cannot load image: %s\n", stbi_failure_reason());
		goto exit;
	}
	
	GenerateAscii(&image, 140);
	
	stbi_image_free(image.image);
	image.image = nullptr;
	
exit:
	if (buffer) free(buffer);
	if (fp) fclose(fp);
	if (isPathAllocated) free(path);

	printf("Press Enter to continue...");
	getchar();
	
	return exit_code;
}
