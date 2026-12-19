#include "unity/unity.h"

#include "library/library.h"
#include "library/parser/catalog.h"
#include "unity/unity_internals.h"

void setUp(){}
void tearDown(){}

void test(void){

    TEST_ASSERT_EQUAL_INT32(32, 31);
}
int main()
{
    UNITY_BEGIN();
    RUN_TEST(test);
    return UNITY_END();
}