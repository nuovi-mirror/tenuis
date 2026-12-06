/* stress-test compiler register allocation */

#include <libt/numbers.h>
#include <libt/stdio.h>

word total;

void pr (word v) {
	byte b[16] = {0};
	wordtostr(b, 16, v);
	print(tstdout, b);
	print(tstdout, " ");
}

word ack (word m, word n) {
	if (m == 0) return n + 1;
	if (n == 0) return ack(m - 1, 1);
	return ack(m - 1, ack(m, n - 1));
}

word tri (word a, word b, word c, word d, word e) {
	word x = a * 2;
	word y = b * 3;
	word z = c + d;
	if (e == 0) return x + y + z;
	word r = tri(a + 1, b + 1, c + 1, d + 1, e - 1);
	return r + x * y - z + a + b + c + d;
}

word is_even (word n);
word is_odd (word n) { if (n == 0) return 0; return is_even(n - 1); }
word is_even (word n) { if (n == 0) return 1; return is_odd(n - 1); }

word, word, word, word, word five (word n) {
	word a; word b; word c; word d; word e;
	if (n == 0) return 1, 2, 3, 4, 5;
	a, b, c, d, e = five(n - 1);
	return a + n, b + n, c * 2, d - 1, e + a;
}

/* every kind of operand mix */
word alu (word a, word b) {
	word x = a - 5;
	word y = 100 - a;
	word z = a / 3;
	word w = b % 7;
	word s = a << 2;
	word t = b >> 1;
	word n = -a;
	word m = ~b;
	word p = a & 255;
	word q = b | 16;
	word r = a ^ b;
	word u = 3 * a;
	word k = 40 / (b + 1);
	word j = 9 << a;
	word l = 1000 >> 3;
	return x + y * 2 + z * 3 + w * 5 + s + t + n + m + p + q + r + u + k + j % 97 + l;
}

word cmp (word a, word b) {
	bool c1 = a < b;
	bool c2 = a <= b;
	bool c3 = a > b;
	bool c4 = a >= b;
	bool c5 = a == b;
	bool c6 = a != b;
	word r = 0;
	if (a < b) r += 1;
	if (a <= b) r += 2;
	if (a > b) r += 4;
	if (a >= b) r += 8;
	if (a == b) r += 16;
	if (a != b) r += 32;
	if (a < 7) r += 64;
	if (a > 7) r += 128;
	if (a == 7) r += 256;
	if (b != 0) r += 512;
	if (b == 0) r += 1024;
	if (c1) r += 10000;
	if (c2) r += 20000;
	if (c3) r += 40000;
	if (c4) r += 80000;
	if (c5) r += 160000;
	if (c6) r += 320000;
	return r;
}

word bytes (word n) {
	byte buf[16] = {0};
	byte *p = buf;
	word s = 0;
	for (word i = 0; i < 16; i++) { buf[i] = (byte)(i * n); }
	for (word i = 0; i < 16; i++) { s += *p; p++; }
	return s + buf[5];
}

word wordptr (word n) {
	word arr[8] = {0};
	word *p = arr;
	word s = 0;
	for (word i = 0; i < 8; i++) { *p = i * n; p++; }
	p = arr;
	for (word i = 0; i < 8; i++) { s += *p + i; p++; }
	return s;
}

/* two functions that never run together may share registers; main's locals must survive both */
word f1 (word n) { word a = n; word b = n + 1; word c = 0; for (word i = 0; i < 10; i++) { c += a * b + i; a++; b += 2; } return c; }
word f2 (word n) { word x = n * 3; word y = 5; word z = 0; for (word i = 0; i < 10; i++) { z += x - y + i; x += 2; y++; } return z; }

/* a chain of calls, locals live across each */
word c3 (word n) { word a = n * 2; word b = a + 1; return a * b; }
word c2 (word n) { word a = n + 1; word b = c3(a); word c = a + b; return c * 2 + a; }
word c1 (word n) { word a = n + 7; word b = c2(a); word c = a * b; return c + a + b; }

void args5 (word a, word b, word c, word d, word e) { pr(a + b * 2 + c * 3 + d * 4 + e * 5); }


word spill (word n) {
	word v0 = n + 1;
	word v1 = n + 4;
	word v2 = n + 7;
	word v3 = n + 10;
	word v4 = n + 13;
	word v5 = n + 16;
	word v6 = n + 19;
	word v7 = n + 22;
	word v8 = n + 25;
	word v9 = n + 28;
	word v10 = n + 31;
	word v11 = n + 34;
	word v12 = n + 37;
	word v13 = n + 40;
	word v14 = n + 43;
	word v15 = n + 46;
	word v16 = n + 49;
	word v17 = n + 52;
	word v18 = n + 55;
	word v19 = n + 58;
	word v20 = n + 61;
	word v21 = n + 64;
	word v22 = n + 67;
	word v23 = n + 70;
	word v24 = n + 73;
	word v25 = n + 76;
	word v26 = n + 79;
	word v27 = n + 82;
	word v28 = n + 85;
	word v29 = n + 88;
	word v30 = n + 91;
	word v31 = n + 94;
	word v32 = n + 97;
	word v33 = n + 100;
	word v34 = n + 103;
	word v35 = n + 106;
	word v36 = n + 109;
	word v37 = n + 112;
	word v38 = n + 115;
	word v39 = n + 118;
	word v40 = n + 121;
	word v41 = n + 124;
	word v42 = n + 127;
	word v43 = n + 130;
	word v44 = n + 133;
	word v45 = n + 136;
	word v46 = n + 139;
	word v47 = n + 142;
	word v48 = n + 145;
	word v49 = n + 148;
	word v50 = n + 151;
	word v51 = n + 154;
	word v52 = n + 157;
	word v53 = n + 160;
	word v54 = n + 163;
	word v55 = n + 166;
	word v56 = n + 169;
	word v57 = n + 172;
	word v58 = n + 175;
	word v59 = n + 178;
	word v60 = n + 181;
	word v61 = n + 184;
	word v62 = n + 187;
	word v63 = n + 190;
	word v64 = n + 193;
	word v65 = n + 196;
	word v66 = n + 199;
	word v67 = n + 202;
	word v68 = n + 205;
	word v69 = n + 208;
	word acc = 0;
	for (word k = 0; k < 5; k++) {
		acc += (v0 + 0) ^ (v1 + 1) ^ (v2 + 2) ^ (v3 + 3) ^ (v4 + 4) ^ (v5 + 5) ^ (v6 + 6) ^ (v7 + 7) ^ (v8 + 8) ^ (v9 + 9) ^ (v10 + 10) ^ (v11 + 11) ^ (v12 + 12) ^ (v13 + 13) ^ (v14 + 14) ^ (v15 + 15) ^ (v16 + 16) ^ (v17 + 17) ^ (v18 + 18) ^ (v19 + 19) ^ (v20 + 20) ^ (v21 + 21) ^ (v22 + 22) ^ (v23 + 23) ^ (v24 + 24) ^ (v25 + 25) ^ (v26 + 26) ^ (v27 + 27) ^ (v28 + 28) ^ (v29 + 29) ^ (v30 + 30) ^ (v31 + 31) ^ (v32 + 32) ^ (v33 + 33) ^ (v34 + 34) ^ (v35 + 35) ^ (v36 + 36) ^ (v37 + 37) ^ (v38 + 38) ^ (v39 + 39) ^ (v40 + 40) ^ (v41 + 41) ^ (v42 + 42) ^ (v43 + 43) ^ (v44 + 44) ^ (v45 + 45) ^ (v46 + 46) ^ (v47 + 47) ^ (v48 + 48) ^ (v49 + 49) ^ (v50 + 50) ^ (v51 + 51) ^ (v52 + 52) ^ (v53 + 53) ^ (v54 + 54) ^ (v55 + 55) ^ (v56 + 56) ^ (v57 + 57) ^ (v58 + 58) ^ (v59 + 59) ^ (v60 + 60) ^ (v61 + 61) ^ (v62 + 62) ^ (v63 + 63) ^ (v64 + 64) ^ (v65 + 65) ^ (v66 + 66) ^ (v67 + 67) ^ (v68 + 68) ^ (v69 + 69);
		v0 = v0 + v1;
		v7 = v7 + v8;
		v14 = v14 + v15;
		v21 = v21 + v22;
		v28 = v28 + v29;
		v35 = v35 + v36;
		v42 = v42 + v43;
		v49 = v49 + v50;
		v56 = v56 + v57;
		v63 = v63 + v64;
	}
	return acc + v0 + v69;
}


void main (void) {
	word m1 = 12345;
	word m2 = 678;
	word m3 = 9;
	word r1 = f1(3);
	word r2 = f2(4);
	pr(r1); pr(r2); pr(m1); pr(m2); pr(m3);
	pr(ack(2, 3)); pr(ack(3, 3));
	pr(tri(1, 2, 3, 4, 6));
	pr(is_even(10)); pr(is_odd(10)); pr(is_even(7));
	{
		word a; word b; word c; word d; word e;
		a, b, c, d, e = five(4);
		pr(a); pr(b); pr(c); pr(d); pr(e);
	}
	pr(alu(17, 5)); pr(alu(1000, 33));
	pr(cmp(3, 9)); pr(cmp(9, 3)); pr(cmp(7, 7)); pr(cmp(0, 0));
	pr(bytes(3)); pr(bytes(11));
	pr(wordptr(4));
	pr(c1(5));
	args5(1, 2, 3, 4, 5);
	pr(spill(2)); pr(spill(100));
	pr(m1 + m2 + m3);
	print(tstdout, "\n");
}
