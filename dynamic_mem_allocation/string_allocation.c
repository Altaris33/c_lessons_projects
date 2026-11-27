#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *read_line()
{
    size_t capacity = 16;
    size_t len = 0;

    char *buffer = malloc(capacity);

    if(!buffer)
    {
        return NULL;
    }

    int ch;

    while ((ch = getchar()) != '\n' && ch != EOF)
    {
        if(len + 1 >= capacity)
        {
            size_t new_capacity = capacity * 2;
            char *temp = realloc(buffer, new_capacity);

            if (temp == NULL)
            {
                printf("Re-allocation failed.\n");
                free(buffer);
                return NULL;
            }
            buffer = temp;
            capacity = new_capacity;
        }
        buffer[len] = (char) ch;
        len++;
    }
    buffer[len] = '\0';
    return buffer;
}

int main() 
{
    printf("Dynamic Memory Allocation with Character Arrays\n");

    // Standard way of dynamically init a C string (content + the null character '\0')
    const char *source = "Alice";
    char *name = malloc(strlen(source) + 1);

    if (name == NULL)
    {
        return 1;
    }

    strcpy(name, source);

    printf("name: %s\n", name);

    // Manually copying a string, not forgetting the terminating null character '\0'
    size_t len = strlen(source);
    char *copy = malloc(len + 1);

    if(copy) 
    {
        for (int i = 0; i <=len; i++)
        {
            copy[i] = source[i];
        }
    }
    
    printf("copy: %s\n", copy);

    free(copy);
    free(name);

    // User input with a fixed-sized array, i.e without dynamic memory techniques
    // Room for at most: 99 characters + '\0'
    char first_name[100];

    printf("Enter name: ");
    fgets(first_name, sizeof first_name, stdin);
    printf("Name: %s\n", first_name);

    char content[200];
    FILE *pFile;
    pFile = fopen("/Users/jeremielaera/c_lessons_projects/dynamic_mem_allocation/file_1.txt", "r");

    if (!pFile)
    {
        perror("Error allocating the file pointer.\n");
        return 1;
    }

    if (fgets(content, sizeof content, pFile) != NULL)
    {
        printf("file content: %s\n", content);
    }
    fclose(pFile);

    // The newline issue with fgets()
    char new_name[100];

    printf("Enter name: ");

    if (fgets(new_name, sizeof new_name, stdin) == NULL)
    {
        return 1;
    }
    new_name[strcspn(new_name, "\n")] = '\0';
    printf("Name: %s\n", new_name);

    // Dynamic input unknown length
    printf("Enter text: ");
    char *text = read_line();

    if(!text) 
    {
        printf("Failed to allocate 'text'\n");
        return 1;
    }

    printf("You entered: %s\n", text);
    free(text);

    return 0;
}