char *itoa(int value, char *str, int base)
{
    char *rc = str;
    char *ptr = str;
    char *low;

    // Check for an unsupported base
    if (base < 2 || base > 36)
    {
        *str = '\0';
        return str;
    }

    // Process negative numbers for decimal base
    if (value < 0 && base == 10)
    {
        *ptr++ = '-';
    }

    low = ptr;

    // Extract digits in reverse order
    do
    {
        int idx = value % base;
        if (idx < 0)
            idx = -idx; // Handle negative remainder
        *ptr++ = "0123456789abcdefghijklmnopqrstuvwxyz"[idx];
        value /= base;
    } while (value != 0);

    // Null-terminate the string
    *ptr-- = '\0';

    // Reverse the string in place
    while (low < ptr)
    {
        char tmp = *low;
        *low++ = *ptr;
        *ptr-- = tmp;
    }

    return rc;
}