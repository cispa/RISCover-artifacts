/*Copyright 2019-2021 T-Head Semiconductor Co., Ltd.

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

    http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.
*/
#include "stdio.h"

int main (void)
{
  printf("Enabling FPU and vector unit...\n");
  /* asm volatile("li   x3, 0x802000\n\t" */

  // As documented here:
  // https://occ-intl-prod.oss-ap-southeast-1.aliyuncs.com/resource/XuanTie-OpenC910-UserManual.pdf

  // Enable FPU
  asm volatile("li   x3, 0x0002000\n\t"
                "csrs mstatus,x3\n\t");

  // Enable Vector
  asm volatile("li   x3, 0x0800000\n\t"
                "csrs mstatus,x3\n\t");

  // Disable Vector
  /* asm volatile("li   x3, 0x1800000\n\t" */
  /*               "csrc mstatus,x3\n\t"); */

  // Disable FPU
  /* asm volatile("li   x3, 0x0006000\n\t" */
  /*               "csrc mstatus,x3\n\t"); */

  // Disabling FPU leads to "simulation finished with error"
  double x=3.0,y=10.0,res;
  asm volatile("fdiv.d %0,%1,%2"
                : "=f"(res)
                : "f"(x),"f"(y));
  printf("Division works: %lf\n", res);
  fflush(stdout);

#ifdef RUN_VECTOR_INSTR
  // Running any vector instruction fails:
  /* 10230: 00007057      vsetvli zero, zero, e8, m1, tu, mu */
  /* 10234: 5e054057      vmv.v.x v0, a0 */
  /* 10238: 10028027      <unknown> */
  asm volatile(".long 0x5e054057");
  // Nop
  /* asm volatile(".long 0x13"); */
#endif

  printf("Finished successfully!\n");
  fflush(stdout);

  return 0;
}

