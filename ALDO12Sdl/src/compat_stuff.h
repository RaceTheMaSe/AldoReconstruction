#pragma once
#if defined(_WIN32) /*&& __cplusplus < 201103L*/
int usleep(unsigned int usec);
#endif
