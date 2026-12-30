#include <vulkan/vulkan.h>
#include <stdio.h>    // printf
#include <stdlib.h>   // malloc/free

struct VulkanContext
{
    VkInstance instance = VK_NULL_HANDLE;
    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
};

void initVulkan(VulkanContext& context)
{
    // 1. Create instance
    VkApplicationInfo appInfo = {};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName = "Mini Vulkan App";
    appInfo.apiVersion = VK_API_VERSION_1_0;

    VkInstanceCreateInfo createInfo = {};
    createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    createInfo.pApplicationInfo = &appInfo;
    VkResult result = vkCreateInstance(&createInfo, NULL, &context.instance);
    if (result != VK_SUCCESS)
    {
        fprintf(stderr, "vkCreateInstance failed: %d\n", result);
        exit(1);
    }

    // 2. Enumerate physical devices
    uint32_t deviceCount = 0;
    vkEnumeratePhysicalDevices(context.instance, &deviceCount, NULL);
    if (deviceCount == 0)
    {
        fprintf(stderr, "No Vulkan-capable GPUs found!\n");
        exit(1);
    }

    VkPhysicalDevice* devices = (VkPhysicalDevice*)malloc(deviceCount * sizeof(VkPhysicalDevice));
    vkEnumeratePhysicalDevices(context.instance, &deviceCount, devices);

    // 3. Query and print device properties
    for (uint32_t i = 0; i < deviceCount; i++)
    {
        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(devices[i], &props);

        VkPhysicalDeviceMemoryProperties memProps;
        vkGetPhysicalDeviceMemoryProperties(devices[i], &memProps);

        uint32_t major = VK_API_VERSION_MAJOR(props.apiVersion);
        uint32_t minor = VK_API_VERSION_MINOR(props.apiVersion);
        uint32_t patch = VK_API_VERSION_PATCH(props.apiVersion);

        printf("Device: %s\n", props.deviceName);
        printf("  Type:  %d\n", (int)props.deviceType);
        printf("  API:   %u.%u.%u\n", major, minor, patch);

        // Memory types
        for (uint32_t j = 0; j < memProps.memoryHeapCount; j++)
        {
            printf("  Heap %u: %llu MB", j,
                   (unsigned long long)(memProps.memoryHeaps[j].size / (1024 * 1024)));
            if (memProps.memoryHeaps[j].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT)
                printf(" (device local)");
            printf("\n");
        }
        printf("\n");
    }

    // 4. Pick the first device
    context.physicalDevice = devices[0];

    free(devices);
}

int main()
{
    // init:
    VulkanContext context;
    initVulkan(context);

    // do stuff:
    // use context.physicalDevice ...

    // deinit:
    vkDestroyInstance(context.instance, nullptr);
    return 0;
}