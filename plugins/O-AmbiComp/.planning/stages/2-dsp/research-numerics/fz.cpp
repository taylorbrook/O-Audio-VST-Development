#include <cstdio>
#include <cstring>
#include <cstdint>
int main(){ volatile float d; uint32_t u=0x00000123u; float f; std::memcpy(&f,&u,4); d=f; volatile float one=1.0f; volatile float nz=-0.0f;
 uint64_t fpcr; __asm__ volatile("mrs %0, fpcr":"=r"(fpcr)); uint64_t on=fpcr|(1u<<24); __asm__ volatile("msr fpcr, %0"::"r"(on));
 float r=d*one, z=nz*one; uint32_t a,b; std::memcpy(&a,&r,4); std::memcpy(&b,&z,4);
 std::printf("FZ on: denormal 0x00000123 * 1.0f -> 0x%08x ; -0.0f * 1.0f -> 0x%08x\n",a,b); }
