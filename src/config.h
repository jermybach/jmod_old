#ifndef __CONFIG_H
#define __CONFIG_H

#define COUNT_OF(x) ((sizeof(x)/sizeof(0[x])) / ((size_t)(!(sizeof(x) % sizeof(0[x])))))

#define __USE_GL_RENDERER 1
//#define __USE_DX_RENDERER 1
//#define __USE_VK_RENDERER 1

#endif