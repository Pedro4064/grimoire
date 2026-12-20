#include <stdio.h>
#include <string.h>

#include "unity/unity.h"
#include "unity/unity_internals.h"

#include "library/library.h"
#include "library/parser/catalog.h"

#define ARTIFACTS_PATH "../fs"
#define INDEX_PATH ARTIFACTS_PATH"/books/index"

#define OK 0
#define FAILED -1
#define BUFFER_SIZE 100
#define BOOK_ENTRIES_MAX 10

void setUp(){}
void tearDown(){}

static char buffer[BUFFER_SIZE];
static struct lib_book_entry book_list[BOOK_ENTRIES_MAX] = {0};

static void prep_test()
{
    memset(buffer, 0, sizeof(buffer));
    memset(book_list, 0, sizeof(book_list));
}

static int load_file(char *file_path, char *buffer, int buffer_size)
{
    FILE *file = fopen(INDEX_PATH, "r");
    if (NULL == file){
        TEST_FAIL_MESSAGE("Cannot find file index file\n");
        return FAILED;
    }

    fread(buffer, sizeof(buffer[0]), BUFFER_SIZE, file);
    fclose(file);
    return OK;
}

void test(void)
{

    prep_test();
    int ret = load_file(INDEX_PATH, buffer, BUFFER_SIZE);
    if (OK != ret)
        return;

    printf("%s\n", buffer);
    parse_catalog(buffer, sizeof(buffer), (struct lib_book_entry*)&book_list, BOOK_ENTRIES_MAX);
    TEST_ASSERT_EQUAL_INT32(32, 31);
}
int main()
{
    UNITY_BEGIN();
    RUN_TEST(test);
    return UNITY_END();
}