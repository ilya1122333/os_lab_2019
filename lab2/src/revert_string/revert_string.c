#include "revert_string.h"
#include <string.h>

void RevertString(char *str)
{
	// int left = 0;
    int n = strlen(str);

    for (int i=0; i<n/2; i++) {
        char temp = str[i];
        str[i] = str[n-i-1];
        str[n-i-1] = temp;
    }


    // while (left < right) {
    //     char temp = str[left];
    //     str[left] = str[right];
    //     str[right] = temp;

    //     left++;
    //     right--;
    // }
	// your code here
}

