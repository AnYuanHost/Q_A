#include"InPut.h"

#define FunctionIndex 4

#if (FunctionIndex == 1)

int main() {
	printf("2021204478\n");
	printf("End Return: 0\n");
	return 0;
}

#elif (FunctionIndex == 2)

		int		main(   )     {
		printf(		"2021204478\n"		);
			printf(		"End Return: 0\n"		);
	return			0;
			}

#elif (FunctionIndex == 3)

int IntA = 0, IntB;
const int IntC = 1;

int IntArrayA[3] = { 1,2,3 };
int IntArrayB[3][3] = { 1,2,3,4,5,6,7,8,9 };
const int IntAArrayA[3] = { 3,1,2 };
const int IntAArrayB[3][3] = { {9,8,7},{6,5,4},{3,2,1} };

int main() {
	printf("2021204478\n");

	IntB = 2;

	printf("IntA: %d, IntB: %d, IntC: %d\n", IntA, IntB, IntC);

	printf("IntArrayA[0]: %d\n", IntArrayA[0]);

	printf("IntArrayB[0][0]: %d\n", IntArrayB[0][0]);

	printf("IntArrayB[2][2]: %d\n", IntArrayB[2][2]);

	IntArrayB[0][0] = 9;

	IntArrayB[2][2] = 1;

	printf("Update: IntArrayB[0][0]: %d\n", IntArrayB[0][0]);

	printf("Update: IntArrayB[2][2]: %d\n", IntArrayB[2][2]);

	printf("End Return: 0\n");
	return 0;
}


#elif (FunctionIndex == 4)

int AddFunction(int a, int b) {
	return a + b;
}

int SubFunction(int a, int b) {
	int c = a - b;
	return c;
}

void PutInt(int a) {
	printf("%d", a);
	return;
}

void PrintfID() {
	printf("2021204478\n");
	return;
}

int PutArray(int ArrayA[], int ArrayB[][3]) {
	printf("ArrayA[0] + ArrayB[0][0]: %d\n", ArrayA[0] + ArrayB[0][0]);
	return  ArrayA[0] + ArrayB[0][0];
}

int HeadSum(int a, int ArrayA[], int AArrayB[][3]) {
	return a + ArrayA[0] + AArrayB[0][0];
}

int main() {
	PrintfID();

	int a = 1;
	int b = 2;
	int c;
	c = 3;

	int IntArrayA[3] = { 1,2,3 };
	int IntArrayB[3][3] = { 1,2,3,4,5,6,7,8,9 };

	PutInt(a);

	printf("a: %d, b: %d, c: %d\n", a, b, c);

	a = AddFunction(a, b);

	printf("a: %d, b: %d, c: %d\n", a, b, c);

	c = AddFunction(a, b);

	printf("a: %d, b: %d, c: %d\n", a, b, c);

	b = AddFunction(a, c);

	printf("a: %d, b: %d, c: %d\n", a, b, c);

	c = SubFunction(a, b);

	printf("a: %d, b: %d, c: %d\n", a, b, c);

	printf("a Add a Add b : %d\n", a + AddFunction(a, b));

	a = HeadSum(a, IntArrayA, IntArrayB);

	printf("a: %d\n", a);

	PutArray(IntArrayB[1], IntArrayB);

	printf("End Return: 0\n");
	return 0;
}


#elif (FunctionIndex == 5)

int main() {
	printf("2021204478\n");

	int midI = 0;
	midI = getint();
	int midJ = 0;
	midJ = getint();

	while (midI != midJ && midJ != 3) {
		if (midI == 0) {
			printf("midI: 0, midJ: %d\n", midJ);
		}
		else {
			printf("midI: %d, midJ: %d\n", midI, midJ);
		}

		printf("Positive midI: %d\n", +midI);
		printf("Negative midI: %d\n", -midI);
		printf("midI Add midJ: %d\n", midI + midJ);
		printf("midI Sub midJ: %d\n", midI - midJ);
		printf("midI Mul midJ: %d\n", midI * midJ);
		printf("midI Div midJ: %d\n", midI / midJ);
		printf("midI Mod midJ: %d\n", midI % midJ);
		printf("midJ Add midI Div midJ Sub midI: %d\n", midJ + midI / midJ - midI);
		printf("midJ Add B midI Div midJ B Sub midI: %d\n", midJ + (midI / midJ) - midI);

		if (midI < midJ || midI <= 1) {
			printf("midI Less midJ Or midI LE 1\n");
			midI = midI + 1;
			midJ = midJ - 1;
			continue;
		}
		else {

		}
		if (midJ > midI && midJ >= 4) {
			printf("midJ Greater midI And midJ GE 4\n");
			midI = midI + 1;
			midJ = midJ - 1;
			break;
		}
		if (! midI == 1) {
			printf("Not B midI Equal 1 B\n");
			1;
		}
		if (midI == 3) {
			printf("End Return: 1\n");
			return 1;
		}

		midI = midI + 1;
		midJ = midJ - 1;
	}

	printf("End Return: 0\n");
	return 0;
}

#elif (FunctionIndex == 6)



#else

int main() {
	return 0;
}

#endif