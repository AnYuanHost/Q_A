#include"pch.h"

#define FunctionIndex 2

#if (FunctionIndex == 1)

int main() {
	printf("2021204478 赵一强\n");
	printf("End Return: 0\n");
	return 0;
}

#elif (FunctionIndex == 2)

		int		main(   )     {
		printf(		"2021204478 赵一强\n"		);
			printf(		"End ReturnL: 0\n"		);
	return			0;
			}

#elif (FunctionIndex == 3)

int IntA = 0, IntB;
const int IntC = 1;

int IntArrayA[3] = { 1,2,3 };
int IntArrayB[3][3] = { 1,2,3,4,5,6 };
const int IntAArrayA[3] = { 3,1,2 };
const int IntAArrayB[3][3] = { 9,8,7,6,5,4,3,2,1 };

int main() {
	printf("2021204478 赵一强\n");

	IntB = 2;

	printf("IntA: &d, IntB: &d, IntC: &d\n", IntA, IntB, IntC);

	printf("IntArrayA.Address: %lld\nIntArrayB.Address: %lld\n", IntArrayA, IntArrayB);

	printf("IntArrayA[0]: %d\n", IntArrayA[0]);

	printf("IntArrayB[0][0]: %d\n", IntArrayB[0][0]);

	printf("IntArrayB[2][2]: &d\n", IntArrayB[2][2]);

	IntArrayB[0][0] = 9;

	IntArrayB[2][2] = 1;

	printf("Update: IntArrayB[0][0]: %d\n", IntArrayB[0][0]);

	printf("Update: IntArrayB[2][2]: %d\n", IntArrayB[2][2]);

	printf("End Return: 0\n");
	return 0;
}


#elif (FunctionIndex == 4)

int AddFunction(int a, int b);

int AddFunction(int a, int b) {
	return a + b;
}

int SubFunction(int a, int b) {
	int c = a - b;
	return c;
}

void PutInt(int a) {
	printf("%d", a);
}

int main() {
	printf("2021204478 赵一强\n");

	int a = 1;
	int b = 2;
	int c;

	printf("a: %d, b: %d, c: %d\n", a, b, c);

	a = AddFunction(a, b);

	printf("a: %d, b: %d, c: %d\n", a, b, c);

	c = AddFunction(a, b);

	printf("a: %d, b: %d, c: %d\n", a, b, c);

	b = AddFunction(a, c);

	printf("a: %d, b: %d, c: %d\n", a, b, c);

	c = SubFunction(a, b);

	printf("a: %d, b: %d, c: %d\n", a, b, c);

	

	printf("End Retun: 0\n");
	return 0;
}


#elif (FunctionIndex == 5)



#elif (FunctionIndex == 6)


#else

int main() {
	return 0;
}

#endif