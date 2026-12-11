int split(char *str, char delim, char *result[]) {
    int count = 0;
    result[count] = str;
    count++;

    for (int i = 0; str[i] != '\0'; i++) {
        if (str[i] == delim) {
            str[i] = '\0'; // overwrite the delimiter with NULL TERMINATOR
            result[count] = &str[i + 1];
            count++;
        }
    }
    return count;
}
