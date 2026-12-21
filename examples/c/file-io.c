#include <stdio.h>
#include <string.h>

global word fails = 0;

void check (const char *name, bool ok) {
	if (ok) printf("PASS %s\n", name);
	else { printf("FAIL %s\n", name); fails++; }
}

void run (const char *path) {
	byte buf[32];
	printf("-- %s\n", path);
	remove(path);
	check("r on missing file fails", fopen(path, "r") == NULL);
	check("append mode rejected", fopen(path, "a") == NULL);

	FILE *f = fopen(path, "w");
	check("w creates", f != NULL);
	if (f == NULL) return;
	check("fwrite", fwrite("hello world", 1, 11, f) == 11);
	check("ftell", ftell(f) == 11);
	check("fseek set", fseek(f, 6, SEEK_SET) == 0);
	check("overwrite", fwrite("THERE", 1, 5, f) == 5);
	fclose(f);

	f = fopen(path, "r");
	check("reopen r", f != NULL);
	check("fread", fread(buf, 1, 32, f) == 11);
	check("contents", memcmp(buf, "hello THERE", 11) == 0);
	check("feof", feof(f) != 0);
	rewind(f);
	check("fseek cur", fseek(f, 2, SEEK_CUR) == 0 && fread(buf, 1, 3, f) == 3 && memcmp(buf, "llo", 3) == 0);
	check("negative seek fails", fseek(f, -50, SEEK_CUR) == -1);
	rewind(f);
	check("item count", fread(buf, 4, 8, f) == 2);
	check("write on r fails", fwrite("x", 1, 1, f) == 0 && ferror(f) != 0);
	fclose(f);

	f = fopen(path, "w+");
	check("w+ truncates", f != NULL && fread(buf, 1, 32, f) == 0);
	fwrite("ab", 1, 2, f);
	rewind(f);
	check("w+ reads back", fread(buf, 1, 32, f) == 2);
	fclose(f);

	check("remove", remove(path) == 0);
	check("gone", fopen(path, "r") == NULL);
}

int main (void) {
	run("/tmp/ftest-abs.txt");
	run("ftest-rel.txt");
	printf("failures: %u\n", fails);
	return 0;
}
