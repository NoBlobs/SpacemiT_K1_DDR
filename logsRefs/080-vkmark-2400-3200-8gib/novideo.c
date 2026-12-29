// novideo.so (LD_PRELOAD): runs a Vulkan program that wants an X window, such as vkcube --wsi xcb, without X or a display.
// It answers the few xcb calls itself and turns VkSurface of xcb into VK_EXT_headless_surface. The program is not changed.
// At exit it prints the frames per second between frame SKIP and the last one. Frame GRAB is written to the file GRABFILE (PPM).
//   gcc -O2 -shared -fPIC -o novideo.so novideo.c -ldl
#define _GNU_SOURCE
#define VK_NO_PROTOTYPES
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <vulkan/vulkan.h>

static void *(*real_open)(const char *, int);
static void *self, *loader;
static PFN_vkGetInstanceProcAddr gipa; static PFN_vkGetDeviceProcAddr gdpa;
static VkInstance inst; static VkPhysicalDevice pd; static VkDevice dev; static uint32_t family;
static VkSwapchainKHR chain; static VkExtent2D ext; static VkFormat fmt; static VkImage img[16]; static uint32_t nimg;
static double t0, t1; static long frames; static long skip = 100, grab = 50;
#ifdef LINKED	/* the program calls libvulkan itself: only the symbols of the real one are safe */
#define G(f) ((PFN_##f)dlsym(loader, #f))
#define I(f) G(f)
#define D(f) G(f)
#else
#define G(f) ((PFN_##f)gipa(NULL, #f))
#define I(f) ((PFN_##f)gipa(inst, #f))
#define D(f) ((PFN_##f)gdpa(dev, #f))
#endif
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }
static int env(const char *n, int d) { const char *e = getenv(n); return e ? atoi(e) : d; }

void *dlopen(const char *n, int fl)
{
	if (!real_open) real_open = (void *(*)(const char *, int))dlsym(RTLD_NEXT, "dlopen");
	if (n && (!strcmp(n, "libvulkan.so") || !strcmp(n, "libvulkan.so.1") || !strcmp(n, "libxcb.so") || !strcmp(n, "libxcb.so.1"))) {
		Dl_info i;
		if (!loader) { loader = real_open("libvulkan.so.1", RTLD_NOW); if (!loader) return NULL;
			gipa = (PFN_vkGetInstanceProcAddr)dlsym(loader, "vkGetInstanceProcAddr"); skip = env("SKIP", 100); grab = env("GRAB", 50); }
		if (!self && dladdr((void *)now, &i)) self = real_open(i.dli_fname, RTLD_NOW);
		return self;
	}
	return real_open(n, fl);
}

/* ---- xcb, as vkcube uses it */
typedef struct { unsigned seq; } ck;
typedef struct { void *data; int rem, index; } it;
static uint32_t screen[64], ids = 100;
void *xcb_connect(const char *d, int *s) { (void)d; if (s) *s = 0; return screen; }
int xcb_connection_has_error(void *c) { (void)c; return 0; }
void xcb_disconnect(void *c) { (void)c; }
int xcb_flush(void *c) { (void)c; return 1; }
const void *xcb_get_setup(void *c) { (void)c; return screen; }
it xcb_setup_roots_iterator(const void *s) { (void)s; return (it){ screen, 1, 0 }; }
void xcb_screen_next(it *i) { i->rem--; }
uint32_t xcb_generate_id(void *c) { (void)c; return ids++; }
#define COOKIE(f) ck f(void) { return (ck){ 1 }; }
COOKIE(xcb_create_window) COOKIE(xcb_map_window) COOKIE(xcb_change_property) COOKIE(xcb_configure_window) COOKIE(xcb_destroy_window) COOKIE(xcb_intern_atom)
void *xcb_intern_atom_reply(void *c, ck k, void **e) { (void)c; (void)k; (void)e; uint32_t *r = calloc(1, 64); r[2] = ids++; return r; }
void *xcb_poll_for_event(void *c) { (void)c; return NULL; }
void *xcb_wait_for_event(void *c) { (void)c; return NULL; }

/* ---- Vulkan */
static VkResult ext_props(const char *l, uint32_t *n, VkExtensionProperties *p)
{
	VkResult r = G(vkEnumerateInstanceExtensionProperties)(l, n, p);
	for (uint32_t i = 0; p && i < *n; i++) if (!strcmp(p[i].extensionName, "VK_EXT_headless_surface")) strcpy(p[i].extensionName, "VK_KHR_xcb_surface");
	return r;
}
static VkResult create_instance(const VkInstanceCreateInfo *c, const VkAllocationCallbacks *a, VkInstance *o)
{
	VkInstanceCreateInfo n = *c; const char *e[64]; uint32_t k = 0;
	for (uint32_t i = 0; i < c->enabledExtensionCount && k < 64; i++) e[k++] = strcmp(c->ppEnabledExtensionNames[i], "VK_KHR_xcb_surface") ? c->ppEnabledExtensionNames[i] : "VK_EXT_headless_surface";
	n.ppEnabledExtensionNames = e; n.enabledExtensionCount = k;
	VkResult r = G(vkCreateInstance)(&n, a, o); if (!r) inst = *o; return r;
}
static VkResult create_surface(VkInstance i, const void *c, const VkAllocationCallbacks *a, VkSurfaceKHR *s)
{
	(void)c; VkHeadlessSurfaceCreateInfoEXT h = { .sType = VK_STRUCTURE_TYPE_HEADLESS_SURFACE_CREATE_INFO_EXT }; return ((PFN_vkCreateHeadlessSurfaceEXT)gipa(i, "vkCreateHeadlessSurfaceEXT"))(i, &h, a, s);
}
static VkBool32 can_present(void) { return VK_TRUE; }
static PFN_vkVoidFunction hook(const char *n);
static PFN_vkVoidFunction my_gdpa(VkDevice d, const char *n) { PFN_vkVoidFunction h = hook(n); return h ? h : gdpa(d, n); }
static VkResult create_device(VkPhysicalDevice p, const VkDeviceCreateInfo *c, const VkAllocationCallbacks *a, VkDevice *o)
{
	VkResult r = I(vkCreateDevice)(p, c, a, o); pd = p; family = c->pQueueCreateInfos[0].queueFamilyIndex; if (!r) { dev = *o; gdpa = I(vkGetDeviceProcAddr); }
	VkPhysicalDeviceProperties q; I(vkGetPhysicalDeviceProperties)(p, &q); fprintf(stderr, "NOVIDEO device %s\n", q.deviceName); return r;
}
static VkResult create_chain(VkDevice d, const VkSwapchainCreateInfoKHR *c, const VkAllocationCallbacks *a, VkSwapchainKHR *o)
{
	VkSwapchainCreateInfoKHR n = *c; n.imageUsage |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
	VkResult r = D(vkCreateSwapchainKHR)(d, &n, a, o); if (r) return r;
	chain = *o; ext = c->imageExtent; fmt = c->imageFormat; nimg = 16; D(vkGetSwapchainImagesKHR)(d, chain, &nimg, img);
	fprintf(stderr, "NOVIDEO swapchain %ux%u, %u images, mode %d, format %d\n", ext.width, ext.height, nimg, c->presentMode, fmt); return r;
}
static void take(VkQueue q, VkImage im)
{
	VkDeviceSize sz = (VkDeviceSize)ext.width * ext.height * 4; VkBuffer b; VkDeviceMemory m; VkMemoryRequirements rq; VkPhysicalDeviceMemoryProperties mp; VkCommandPool cp; VkCommandBuffer cb; uint8_t *p = NULL;
	VkBufferCreateInfo bi = { .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, .size = sz, .usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT };
	D(vkQueueWaitIdle)(q); if (D(vkCreateBuffer)(dev, &bi, NULL, &b)) return; D(vkGetBufferMemoryRequirements)(dev, b, &rq); I(vkGetPhysicalDeviceMemoryProperties)(pd, &mp);
	uint32_t t = 0, w = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT; while (t < mp.memoryTypeCount && (!(rq.memoryTypeBits >> t & 1) || (mp.memoryTypes[t].propertyFlags & w) != w)) t++;
	VkMemoryAllocateInfo ai = { .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, .allocationSize = rq.size, .memoryTypeIndex = t };
	if (D(vkAllocateMemory)(dev, &ai, NULL, &m)) return;
	D(vkBindBufferMemory)(dev, b, m, 0); D(vkMapMemory)(dev, m, 0, sz, 0, (void **)&p); memset(p, 0, sz);
	VkCommandPoolCreateInfo ci = { .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO, .queueFamilyIndex = family }; D(vkCreateCommandPool)(dev, &ci, NULL, &cp);
	VkCommandBufferAllocateInfo ca = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, .commandPool = cp, .commandBufferCount = 1 }; D(vkAllocateCommandBuffers)(dev, &ca, &cb);
	VkCommandBufferBeginInfo be = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; D(vkBeginCommandBuffer)(cb, &be);
	VkImageMemoryBarrier ib = { .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER, .srcAccessMask = VK_ACCESS_MEMORY_WRITE_BIT, .dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT, .oldLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, .newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, .srcQueueFamilyIndex = ~0u, .dstQueueFamilyIndex = ~0u, .image = im, .subresourceRange = { 1, 0, 1, 0, 1 } };
	D(vkCmdPipelineBarrier)(cb, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, NULL, 0, NULL, 1, &ib);
	VkBufferImageCopy r = { .imageSubresource = { 1, 0, 0, 1 }, .imageExtent = { ext.width, ext.height, 1 } }; D(vkCmdCopyImageToBuffer)(cb, im, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, b, 1, &r);
	ib.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL; ib.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR; ib.srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT; ib.dstAccessMask = 0; D(vkCmdPipelineBarrier)(cb, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, NULL, 0, NULL, 1, &ib);
	D(vkEndCommandBuffer)(cb); VkSubmitInfo si = { .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO, .commandBufferCount = 1, .pCommandBuffers = &cb }; D(vkQueueSubmit)(q, 1, &si, VK_NULL_HANDLE); D(vkQueueWaitIdle)(q);
	uint64_t h = 0xcbf29ce484222325; for (VkDeviceSize i = 0; i < sz; i++) h = (h ^ p[i]) * 0x100000001b3; fprintf(stderr, "NOVIDEO frame %ld FNV %016llx\n", frames, (unsigned long long)h);
	int sw = fmt == VK_FORMAT_B8G8R8A8_UNORM || fmt == VK_FORMAT_B8G8R8A8_SRGB; FILE *f = getenv("GRABFILE") ? fopen(getenv("GRABFILE"), "wb") : NULL;
	if (f) { fprintf(f, "P6 %u %u 255\n", ext.width, ext.height); for (VkDeviceSize i = 0; i < sz; i += 4) { uint8_t c[3] = { p[i + (sw ? 2 : 0)], p[i + 1], p[i + (sw ? 0 : 2)] }; fwrite(c, 1, 3, f); } fclose(f); }
	D(vkDestroyCommandPool)(dev, cp, NULL); D(vkDestroyBuffer)(dev, b, NULL); D(vkFreeMemory)(dev, m, NULL);
}
static VkResult present(VkQueue q, const VkPresentInfoKHR *p)
{
	if (++frames == grab) take(q, img[p->pImageIndices[0]]);
	t1 = now(); if (frames == skip) t0 = t1; return D(vkQueuePresentKHR)(q, p);
}
__attribute__((destructor)) static void end(void) { if (frames > skip && t1 > t0) fprintf(stderr, "NOVIDEO %ld frames, %.1f FPS, %.3f ms/frame\n", frames, (frames - skip) / (t1 - t0), (t1 - t0) * 1e3 / (frames - skip)); }
static PFN_vkVoidFunction hook(const char *n)
{
	static const struct { const char *n; void *f; } h[] = { { "vkCreateInstance", create_instance }, { "vkEnumerateInstanceExtensionProperties", ext_props }, { "vkCreateXcbSurfaceKHR", create_surface }, { "vkGetPhysicalDeviceXcbPresentationSupportKHR", can_present }, { "vkCreateDevice", create_device }, { "vkCreateSwapchainKHR", create_chain }, { "vkQueuePresentKHR", present }, { "vkGetDeviceProcAddr", my_gdpa } };
	for (unsigned i = 0; i < sizeof(h) / sizeof(h[0]); i++) if (!strcmp(n, h[i].n)) return (PFN_vkVoidFunction)h[i].f;
	return NULL;
}
#ifndef LINKED
PFN_vkVoidFunction vkGetInstanceProcAddr(VkInstance i, const char *n) { PFN_vkVoidFunction h = !strcmp(n, "vkGetInstanceProcAddr") ? (PFN_vkVoidFunction)vkGetInstanceProcAddr : hook(n); return h ? h : gipa(i, n); }
#endif
