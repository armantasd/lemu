#include<stdio.h>
#include<unistd.h>
#include<stdint.h>

int main()
{
	FILE* fd = fopen("ramfile.txt", "wb");
	uint8_t bytes[] = {
	0b01010000, 
	0b00010100,
	0b01000001,
	0b01001110,
	0b01011110,
	0b00111011,
	0b00000000,
	0b01000000};
	fwrite(bytes, 1, 8, fd);
	fclose(fd);
	return 0;
}
