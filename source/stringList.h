#include <stdio.h>
#include <stdlib.h>

typedef struct {
    char const** items;
    size_t count;
    size_t capacity;
} StringList;

void list_push(StringList* list, char const* str) {
    if (list->count >= list->capacity) {
        size_t new_cap = (list->capacity == 0) ? 4 : list->capacity * 2;
        // char const** new_items = realloc(list->items, new_cap * sizeof(*new_items)); //not for c++ !
        char const** new_items = static_cast<char const**>(
            realloc(list->items, new_cap * sizeof(*new_items))
        );
        if (!new_items) {
            perror("realloc failed");
            exit(EXIT_FAILURE);
        }
        list->items = new_items;
        list->capacity = new_cap;
    }
    list->items[list->count++] = str;
}

void list_free(StringList* list) {
    free(list->items);
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}

/*

// Example consumer expecting char const* const*
void print_extensions(char const* const* names, size_t count) {
    for (size_t i = 0; i < count; ++i) {
        printf("[%zu]: %s\n", i, names[i]);
    }
}

int main(void) {
    StringList list = {0};

    // Dynamically add string literals
    list_push(&list, "VK_KHR_surface");
    list_push(&list, "VK_KHR_win32_surface");
    list_push(&list, "VK_EXT_debug_utils");

    // Implicitly converts char const** to char const* const*
    print_extensions(list.items, list.count);

    list_free(&list);
    return 0;
}

*/
