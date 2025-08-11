#include <stdint.h>
#include <stdio.h>
#include <stddef.h>

#define GET_DUPLICATE 1
#define NOT_DUPLICATE 0

int32_t get_unique_num (int32_t * array, size_t len)
{
    int32_t res = 0;
    int32_t buf_numb;
    uint32_t i = 0;
    uint8_t flag_dublicat = NOT_DUPLICATE;
    
    do
    {
        flag_dublicat = NOT_DUPLICATE;
        res = *(array+i);
        for (uint32_t j = i+1; j < len; j++)
        {
            buf_numb = *(array+j);
            if ((res ^ buf_numb) == 0) //найдено одинакове число
            {
                *(array+j) = *(array+i+1);
                *(array+i+1) = buf_numb;
                flag_dublicat= GET_DUPLICATE;
                i+=2; 
                break;
            }
        } 
    }
    while ((i < len) && (flag_dublicat)); 
    return res;
}

int main(void)
{
    int32_t res = 0;
    int32_t arr [] = {32, 15, -56, 2345, 789, 15, -1011, -56, 32, 2345, 789};
    res = get_unique_num (arr, (sizeof(arr)/sizeof(int32_t)));
    printf ("result=%d, len_array=%ld\r\n", res, (sizeof(arr)/sizeof(int32_t)));
    return 0;
}