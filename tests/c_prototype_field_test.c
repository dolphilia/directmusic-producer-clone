#include "field_edit.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition); \
        prototype_field_end(&field); \
        return EXIT_FAILURE; \
    } \
} while (0)

int main(void)
{
    PrototypeFieldEdit field = {0};
    CHECK(prototype_field_begin(&field, "A日本🎵B"));
    CHECK(!prototype_field_select(&field, (PrototypeTextRange){2, 3}));
    CHECK(prototype_field_select(&field, (PrototypeTextRange){1, strlen("日本")}));
    CHECK(prototype_field_mark(&field, "かな", NULL, (PrototypeTextRange){3, 3}));
    CHECK(strcmp(field.text, "Aかな🎵B") == 0);
    CHECK(field.marked.start == 1 && field.marked.length == 6 && field.selection.start == 4);
    CHECK(prototype_field_mark(&field, "仮名", NULL, (PrototypeTextRange){6, 0}));
    CHECK(strcmp(field.text, "A仮名🎵B") == 0);
    CHECK(prototype_field_cancel_composition(&field));
    CHECK(strcmp(field.text, "A日本🎵B") == 0 && field.selection.start == 1 && field.selection.length == 6);
    CHECK(prototype_field_mark(&field, "日本語", NULL, (PrototypeTextRange){9, 0}));
    CHECK(prototype_field_insert(&field, "日本語", NULL));
    CHECK(strcmp(field.text, "A日本語🎵B") == 0 && field.selection.start == 10 && !field.before_composition);
    const PrototypeTextRange emoji = {10, strlen("🎵")};
    CHECK(prototype_field_insert(&field, "", &emoji));
    CHECK(strcmp(field.text, "A日本語B") == 0);
    CHECK(prototype_field_history(&field, false));
    CHECK(strcmp(field.text, "A日本語🎵B") == 0);
    CHECK(prototype_field_history(&field, false));
    CHECK(strcmp(field.text, "A日本🎵B") == 0 && field.selection.start == 1 && field.selection.length == 6);
    CHECK(!prototype_field_history(&field, false));
    CHECK(prototype_field_history(&field, true));
    CHECK(strcmp(field.text, "A日本語🎵B") == 0);
    CHECK(prototype_field_insert(&field, "\r\n", NULL));
    CHECK(strcmp(field.text, "A日本語\r\n🎵B") == 0);
    CHECK(!prototype_field_history(&field, true));

    CHECK(prototype_field_begin(&field, "' 未確定\r\nCall Main\r\n"));
    CHECK(prototype_field_select(&field, (PrototypeTextRange){2, strlen("未確定")}));
    CHECK(prototype_field_mark(&field, "かくにん", NULL, (PrototypeTextRange){12, 0}));
    CHECK(prototype_field_mark(&field, "確認", NULL, (PrototypeTextRange){6, 0}));
    CHECK(!prototype_field_history(&field, false));
    prototype_field_unmark(&field);
    CHECK(prototype_field_history(&field, false));
    CHECK(strcmp(field.text, "' 未確定\r\nCall Main\r\n") == 0);
    CHECK(prototype_field_history(&field, true));
    CHECK(strcmp(field.text, "' 確認\r\nCall Main\r\n") == 0);
    prototype_field_end(&field);
    return EXIT_SUCCESS;
}
