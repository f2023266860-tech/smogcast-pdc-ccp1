#include <iostream>
#include <omp.h>

int main()
{
    std::cout << "OpenMP is working!" << std::endl;

    #pragma omp parallel
    {
        std::cout << "Hello from thread "
                  << omp_get_thread_num()
                  << std::endl;
    }

    return 0;
}