#include "minunit.h"

#include <limits.h>


MU_TEST(test_a_1) {


}

MU_TEST(test_a_2) {
}



MU_TEST_SUITE(suite_a) {
	MU_RUN_TEST(test_a_1);
	MU_RUN_TEST(test_a_2);
}


int main(int argc, char *argv[]) {
	MU_RUN_SUITE(suite_a);
	MU_REPORT();
	return MU_EXIT_CODE;
}

