#include "GraphicsWrapper.h"
#include <windows.h>
#include <stdio.h>
int getSizeOfType(GLenum type) {
	switch (type) {
	case GL_FLOAT_VEC3:
		return 12;
	case GL_FLOAT_VEC2:
		return 8;
	case GL_FLOAT_VEC4:
		return 16;
	case GL_DOUBLE:
		return 8;
	case GL_FLOAT:
	case GL_INT:
	case GL_UNSIGNED_INT:
		return 4;
	case GL_SHORT:
	case GL_UNSIGNED_SHORT:
		return 2;
	case GL_UNSIGNED_BYTE:
	case GL_BYTE:
		return 1;
	default:
		return 0;
	}
}

void setMat4Row(float* array, float f0, float f1, float f2, float f3) {
	array[0] = f0;
	array[1] = f1;
	array[2] = f2;
	array[3] = f3;
}

void setMat3Row(float* array, float f0, float f1, float f2) {
	array[0] = f0;
	array[1] = f1;
	array[2] = f2;
}

void multMat4(float* arrS, float* arr0, float* arr1) {

}


void debug_log(const char *format, ...) {
    va_list args;
    char buffer[1024]; // Temporary buffer for the formatted string

    va_start(args, format);
    
    // Safely format the text into the string buffer (prevents buffer overflow)
    vsnprintf(buffer, sizeof(buffer), format, args);
    
    va_end(args);

    // Send the formatted string to the Windows debugger
    OutputDebugStringA(buffer);
}

void* offset(void* ptr, size_t offset) {
	return (void*)((char*)ptr + offset);
}

int write_str(FILE* file, std::string str) {
	int length = str.size() + 1;
	fwrite(&length, sizeof(int), 1, file);
	fwrite(str.c_str(), sizeof(char), length, file);
	return sizeof(int) + length * sizeof(char);
}
size_t strs_s(std::string str) {
	return sizeof(int) + ((str.size() + 1) * sizeof(char));
}
