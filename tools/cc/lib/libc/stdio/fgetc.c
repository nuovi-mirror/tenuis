#include <stdio.h>

int fgetc (FILE *file) {
	if (file == NULL) { 
		errno = EINVAL; 
		return(EOF); 
	}

	byte b;
	if (fread(&b, 1, 1, file) != 1) return(EOF);
	return((int)b);
}

int getc (FILE *file) { return(fgetc(file)); }
int getchar (void) { return(fgetc(stdin)); }
