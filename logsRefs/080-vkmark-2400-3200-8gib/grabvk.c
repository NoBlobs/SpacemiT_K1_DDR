// grabvk.so (LD_PRELOAD): for programs linked to libvulkan, such as vkmark: only writes frame GRAB to GRABFILE (see novideo.c)
#define LINKED
#include "novideo.c"
static void start(void) { if (gipa) return; loader = dlopen("libvulkan.so.1", RTLD_NOW) ? loader : NULL; }
#define X __attribute__((visibility("default")))
X VkResult vkCreateInstance(const VkInstanceCreateInfo *c, const VkAllocationCallbacks *a, VkInstance *o) { start(); return create_instance(c, a, o); }
X VkResult vkCreateDevice(VkPhysicalDevice p, const VkDeviceCreateInfo *c, const VkAllocationCallbacks *a, VkDevice *o) { return create_device(p, c, a, o); }
X VkResult vkCreateSwapchainKHR(VkDevice d, const VkSwapchainCreateInfoKHR *c, const VkAllocationCallbacks *a, VkSwapchainKHR *o) { return create_chain(d, c, a, o); }
X VkResult vkQueuePresentKHR(VkQueue q, const VkPresentInfoKHR *p) { return present(q, p); }
