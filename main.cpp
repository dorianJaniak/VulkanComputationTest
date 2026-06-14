#define GLFW_INCLUDE_VULKAN
#include "DataGenerators.h"
#include "Utils.h"
#include "UtilsVulkan.h"
#include <GLFW/glfw3.h>
#include <vulkan/vulkan.h>
#include <iostream>
#include <vector>
#include <array>
#include <string>
#include <chrono>

void destroy(VkDevice& device, VkFence& fence)
{
	if (fence != VK_NULL_HANDLE)
	{
		vkDestroyFence(device, fence, nullptr);
	}
}

void destroy(VkDevice& device, VkShaderModule& shaderModule)
{
	if (shaderModule != VK_NULL_HANDLE)
	{
		vkDestroyShaderModule(device, shaderModule, nullptr);
	}
}

void destroy(VkDevice& device, VkPipelineLayout& layout)
{
	if (layout != VK_NULL_HANDLE)
	{
		vkDestroyPipelineLayout(device, layout, nullptr);
	}
}

void destroy(VkDevice& device, VkDescriptorSetLayout& descriptorSetLayout)
{
	if (descriptorSetLayout != VK_NULL_HANDLE)
	{
		vkDestroyDescriptorSetLayout(device, descriptorSetLayout, nullptr);
	}
}

void destroy(VkDevice& device, VkPipeline& pipeline)
{
	if (pipeline != VK_NULL_HANDLE)
	{
		vkDestroyPipeline(device, pipeline, nullptr);
	}
}

void destroy(VkDevice& logicalDevice, VkCommandPool& commandPool)
{
	if (commandPool != VK_NULL_HANDLE)
	{
		vkDestroyCommandPool(logicalDevice, commandPool, nullptr);
	}
}

void destroy(VkDevice& logicalDevice, VkDescriptorPool& descriptorPool)
{
	if (descriptorPool != VK_NULL_HANDLE)
	{
		vkDestroyDescriptorPool(logicalDevice, descriptorPool, nullptr);
	}
}

void destroy(VkDevice& logicalDevice, VkBuffer& buffer, VkDeviceMemory& deviceMemory)
{
	if (buffer != VK_NULL_HANDLE)
	{
		vkDestroyBuffer(logicalDevice, buffer, nullptr);
		vkFreeMemory(logicalDevice, deviceMemory, nullptr);
	}
}

void destroy(VkDevice& logicalDevice)
{
	if (logicalDevice != VK_NULL_HANDLE)
	{
		vkDestroyDevice(logicalDevice, nullptr);
	}
}

uint32_t findFirstQueueFamily(const std::vector<VkQueueFamilyProperties> props, VkQueueFlags bits)
{
	for (uint32_t i = 0; i < props.size(); ++i)
	{
		if (props[i].queueFlags & bits)
		{
			return i;
		}
	}

	return static_cast<uint32_t>(props.size());
}

bool createInstance(VkInstance& vkInstance)
{
	const char* layers[] = { "VK_LAYER_KHRONOS_validation" };

	VkApplicationInfo applicationInfo{};
	applicationInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
	applicationInfo.pApplicationName = "Vulkan computation test";
	applicationInfo.pEngineName = "Vulkan simplest";
	applicationInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
	applicationInfo.apiVersion = VK_API_VERSION_1_0;
	applicationInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);

	VkInstanceCreateInfo instanceCreateInfo{};
	instanceCreateInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
	instanceCreateInfo.pApplicationInfo = &applicationInfo;
	instanceCreateInfo.ppEnabledLayerNames = layers;
	instanceCreateInfo.enabledLayerCount = 1;

	if (vkCreateInstance(&instanceCreateInfo, nullptr, &vkInstance) != VK_SUCCESS)
	{
		std::cerr << "Could not create Vulkan Instance\n";
		return false;
	}

	return true;
}

unsigned int getBestComputationalDevice(const std::vector<VkPhysicalDevice>& devices)
{
	unsigned int index = 0u;
	VkPhysicalDeviceProperties deviceProps;
	//VkPhysicalDeviceFeatures deviceFeatures;

	//uint32_t maxComputeWorkGroupInvocations = 0u;
	uint64_t maxComputeWorkGroupCount = 0u;

	for (unsigned int i = 0; i < devices.size(); ++i)
	{
		vkGetPhysicalDeviceProperties(devices[i], &deviceProps);
		//vkGetPhysicalDeviceFeatures(devices[i], &deviceFeatures);

		//if (maxComputeWorkGroupInvocations < deviceProps.limits.maxComputeWorkGroupInvocations)
		//{
		//	index = i;
		//	maxComputeWorkGroupInvocations = deviceProps.limits.maxComputeWorkGroupInvocations;
		//}

		const uint32_t(&gc)[3] = deviceProps.limits.maxComputeWorkGroupCount;
		uint64_t groupCount = static_cast<uint64_t>(gc[0]) * static_cast<uint64_t>(gc[1]) * static_cast<uint64_t>(gc[2]);
		if (maxComputeWorkGroupCount < groupCount)
		{
			index = i;
			maxComputeWorkGroupCount = groupCount;
		}
	}

	return index;
}

bool getPhysicalDevice(VkInstance& vkInstance, VkPhysicalDevice& physicalDevice)
{
	uint32_t devicesCount = 0u;
	if (vkEnumeratePhysicalDevices(vkInstance, &devicesCount, nullptr) != VK_SUCCESS)
	{
		std::cerr << "Could not enumerate physical devices (checking count)\n";
		return false;
	}

	std::vector<VkPhysicalDevice> devices(devicesCount);
	if (vkEnumeratePhysicalDevices(vkInstance, &devicesCount, devices.data()) != VK_SUCCESS)
	{
		std::cerr << "Could not enumerate physical devices\n";
		return false;
	}

	if (devices.size())
	{
		unsigned int devIndex = getBestComputationalDevice(devices);
		physicalDevice = devices[devIndex];
	}
	else
	{
		std::cerr << "No devices available\n";
		return false;
	}

	return true;
}

bool prepareComputeDevice(VkPhysicalDevice& physicalDevice, VkDevice& logicalDevice, VkQueue& queue, uint32_t& computingQueueIndex)
{
	uint32_t propsCount = 0;

	// Obtain count
	vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &propsCount, nullptr);

	std::vector<VkQueueFamilyProperties> queueFamilyProps(propsCount);
	vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &propsCount, queueFamilyProps.data());
	computingQueueIndex = findFirstQueueFamily(queueFamilyProps, VK_QUEUE_COMPUTE_BIT | VK_QUEUE_TRANSFER_BIT);

	if (computingQueueIndex == queueFamilyProps.size())
	{
		std::cerr << "Could not find Compute Queue Family\n";
		return false;
	}

	constexpr float queuePriority = 1.0f;

	VkDeviceQueueCreateInfo queueCreateInfo{};
	queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
	queueCreateInfo.queueFamilyIndex = computingQueueIndex;
	queueCreateInfo.queueCount = 1;
	queueCreateInfo.pQueuePriorities = &queuePriority;

	VkDeviceCreateInfo deviceCreateInfo{};
	deviceCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
	deviceCreateInfo.pQueueCreateInfos = &queueCreateInfo;
	deviceCreateInfo.queueCreateInfoCount = 1;

	if (vkCreateDevice(physicalDevice, &deviceCreateInfo, nullptr, &logicalDevice) != VK_SUCCESS)
	{
		std::cerr << "Could not create Computing Logical Device\n";
		return false;
	}

	// Queue is automatically created along Logical Device, but it is required to get handle to it
	vkGetDeviceQueue(logicalDevice, computingQueueIndex, 0, &queue);

	return true;
}

uint32_t getDeviceMemoryIndex(VkPhysicalDevice& device, VkMemoryRequirements& requirements, VkMemoryPropertyFlags expectedType)
{
	VkPhysicalDeviceMemoryProperties properties{};
	vkGetPhysicalDeviceMemoryProperties(device, &properties);

	uint32_t compatibleBits = requirements.memoryTypeBits;

	for (uint32_t i = 0u; i < properties.memoryTypeCount; ++i)
	{
		// Check if following memory type is compatible with required memory type by the object
		bool compatible = (compatibleBits & (1u << i));
		// Check if memory type fulfills expectations of the developer
		bool expected = (properties.memoryTypes[i].propertyFlags & expectedType) == expectedType;
		
		if (compatible && expected)
		{
			return i;
		}
	}

	return VK_MAX_MEMORY_TYPES;
}

bool createBuffer(VkPhysicalDevice& physicalDevice, VkDevice& device, VkBuffer& buffer, VkDeviceMemory& memory, unsigned int bufferSize, VkBufferUsageFlags usage, VkMemoryPropertyFlags expectedFlags)
{
	VkBufferCreateInfo bufferCreateInfo{};
	bufferCreateInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
	bufferCreateInfo.size = bufferSize;
	bufferCreateInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
	bufferCreateInfo.usage = usage;

	if (vkCreateBuffer(device, &bufferCreateInfo, nullptr, &buffer) != VK_SUCCESS)
	{
		std::cerr << "Could not create Buffer\n";
		return false;
	}

	// Tells how many memory is required for specific buffer
	//  it also tells what memory types are compatible with this buffer
	VkMemoryRequirements requirements{};
	vkGetBufferMemoryRequirements(device, buffer, &requirements);

	VkMemoryAllocateInfo allocateInfo{};
	allocateInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
	allocateInfo.allocationSize = requirements.size;
	allocateInfo.memoryTypeIndex = getDeviceMemoryIndex(physicalDevice, requirements, expectedFlags);

	if (allocateInfo.memoryTypeIndex == VK_MAX_MEMORY_TYPES)
	{
		std::cerr << "Could not find expected and compatible memory type\n";
		std::cerr << "Compatible: " << toString(requirements.memoryTypeBits) << std::endl;
		std::cerr << "Expected: " << toString(expectedFlags) << std::endl << std::endl;
		return false;
	}

	if (vkAllocateMemory(device, &allocateInfo, nullptr, &memory) != VK_SUCCESS)
	{
		std::cerr << "Could not allocate Device Memory\n";
		return false;
	}

	std::cout << "Buffer created succesfully\n";
	return true;
}

void updateDescriptorSet(VkDevice& device, VkDescriptorSet& descriptorSet, VkBuffer& inputBuffer, unsigned int inputSize, VkBuffer& outputBuffer, unsigned int outputSize)
{
	VkDescriptorBufferInfo bufferInfo[2];
	bufferInfo[0].buffer = inputBuffer;
	bufferInfo[0].offset = 0u;
	bufferInfo[0].range = inputSize;
	bufferInfo[1].buffer = outputBuffer;
	bufferInfo[1].offset = 0u;
	bufferInfo[1].range = outputSize;

	VkWriteDescriptorSet writeDescriptor{};
	writeDescriptor.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
	writeDescriptor.descriptorCount = 2u;
	writeDescriptor.dstSet = descriptorSet;
	writeDescriptor.dstBinding = 0u;
	writeDescriptor.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
	writeDescriptor.pBufferInfo = bufferInfo;

	vkUpdateDescriptorSets(device, 1u, &writeDescriptor, 0, nullptr);
}

bool createCommandPool(const VkDevice& logicalDevice, VkCommandPool& commandPool, const uint32_t computingQueueIndex)
{
	VkCommandPoolCreateInfo commandPoolCreateInfo{};
	commandPoolCreateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
	commandPoolCreateInfo.queueFamilyIndex = computingQueueIndex;

	if (vkCreateCommandPool(logicalDevice, &commandPoolCreateInfo, nullptr, &commandPool) != VK_SUCCESS)
	{
		std::cerr << "Could not create command pool\n";
		return false;
	}

	return true;
}

bool createCommandBuffer(VkDevice& device, VkCommandPool& commandPool, VkCommandBuffer& commandBuffer)
{
	VkCommandBufferAllocateInfo commandBufferAllocateInfo{};
	commandBufferAllocateInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
	commandBufferAllocateInfo.commandPool = commandPool;
	commandBufferAllocateInfo.commandBufferCount = 1;
	commandBufferAllocateInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;

	if (vkAllocateCommandBuffers(device, &commandBufferAllocateInfo, &commandBuffer) != VK_SUCCESS)
	{
		std::cerr << "Could not allocate Command Buffer\n";
		return false;
	}

	return true;
}

bool createShaderModule(VkDevice &device, VkShaderModule& shaderModule)
{
	std::vector<std::byte> shaderData;
	if (!readBinaryFile("shader.spv", shaderData))
	{
		std::cerr << "Could not load shader data\n";
		return false;
	}

	VkShaderModuleCreateInfo shaderModuleCreateInfo{};
	shaderModuleCreateInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
	shaderModuleCreateInfo.codeSize = shaderData.size();
	shaderModuleCreateInfo.pCode = reinterpret_cast<uint32_t *>(shaderData.data());
	if (vkCreateShaderModule(device, &shaderModuleCreateInfo, nullptr, &shaderModule) != VK_SUCCESS)
	{
		std::cerr << "Could not create Shader Module\n";
		return false;
	}

	return true;
}

bool createDescriptorSetLayout(VkDevice& device, VkDescriptorSetLayout& descriptorSetLayout)
{
	std::array<VkDescriptorSetLayoutBinding, 2> bindings{};
	bindings[0].binding = 0;
	bindings[0].descriptorCount = 1;
	bindings[0].stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
	bindings[0].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
	bindings[1].binding = 1;
	bindings[1].descriptorCount = 1;
	bindings[1].stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
	bindings[1].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;

	VkDescriptorSetLayoutCreateInfo createInfo{};
	createInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
	createInfo.bindingCount = 2;
	createInfo.pBindings = bindings.data();

	if (vkCreateDescriptorSetLayout(device, &createInfo, nullptr, &descriptorSetLayout) != VK_SUCCESS)
	{
		std::cerr << "Could not create Descriptor Set Layout\n";
		return false;
	}

	return true;
}

bool createPipelineLayout(VkDevice& device, VkDescriptorSetLayout& descriptorSetLayout, VkPipelineLayout& layout, unsigned int pushConstantsSize)
{
	VkPushConstantRange pushConstantRanges{};
	pushConstantRanges.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
	pushConstantRanges.offset = 0u;
	pushConstantRanges.size = pushConstantsSize;

	VkPipelineLayoutCreateInfo layoutCreateInfo{};
	layoutCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
	layoutCreateInfo.pSetLayouts = &descriptorSetLayout;
	layoutCreateInfo.setLayoutCount = 1u;
	layoutCreateInfo.pPushConstantRanges = &pushConstantRanges;
	layoutCreateInfo.pushConstantRangeCount = 1u;

	if (vkCreatePipelineLayout(device, &layoutCreateInfo, nullptr, &layout) != VK_SUCCESS)
	{
		std::cerr << "Could not create Pipeline Layout\n";
		return false;
	}

	return true;
}

bool createPipeline(VkDevice& device, VkPipelineLayout& pipelineLayout, VkPipeline& pipeline)
{
	VkShaderModule shaderModule = VK_NULL_HANDLE;
	if (!createShaderModule(device, shaderModule))
	{
		return false;
	}

	VkComputePipelineCreateInfo pipelineCreateInfo{};
	pipelineCreateInfo.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
	pipelineCreateInfo.layout = pipelineLayout;
	pipelineCreateInfo.basePipelineIndex = -1;

	//pipelineCreateInfo.stage = VkPipelineShaderStageCreateInfo{};
	pipelineCreateInfo.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
	pipelineCreateInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
	pipelineCreateInfo.stage.pName = "main";
	pipelineCreateInfo.stage.module = shaderModule;

	if (vkCreateComputePipelines(device, VK_NULL_HANDLE, 1, &pipelineCreateInfo, nullptr, &pipeline) != VK_SUCCESS)
	{
		std::cerr << "Could not create pipeline\n";
		return false;
	}

	destroy(device, shaderModule);

	return true;
}

bool createDescriptorPool(VkDevice& device, VkDescriptorPool& descriptorPool)
{
	VkDescriptorPoolSize poolSize{};
	poolSize.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
	poolSize.descriptorCount = 2u;

	VkDescriptorPoolCreateInfo createInfo{};
	createInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
	createInfo.maxSets = 1u;
	createInfo.pPoolSizes = &poolSize;
	createInfo.poolSizeCount = 1u;

	if (vkCreateDescriptorPool(device, &createInfo, nullptr, &descriptorPool) != VK_SUCCESS)
	{
		std::cerr << "Could not create Descriptor Pool\n";
		return false;
	}

	return true;
}

bool createDescriptorSet(VkDevice& device, VkDescriptorPool& descriptorPool, VkDescriptorSetLayout& descriptorSetLayout, VkDescriptorSet& descriptorSet)
{
	VkDescriptorSetAllocateInfo allocateInfo{};
	allocateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
	allocateInfo.descriptorSetCount = 1;
	allocateInfo.pSetLayouts = &descriptorSetLayout;
	allocateInfo.descriptorPool = descriptorPool;

	if (vkAllocateDescriptorSets(device, &allocateInfo, &descriptorSet) != VK_SUCCESS)
	{
		std::cerr << "Could not allocate Descriptor Set\n";
		return false;
	}

	return true;
}

bool beginCommandBuffer(VkCommandBuffer& commandBuffer)
{
	VkCommandBufferBeginInfo beginInfo{};
	beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
	beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

	if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS)
	{
		std::cerr << "Could not begin command buffer\n";
		return false;
	}

	return true;
}

void bindPipeline(VkCommandBuffer& commandBuffer, VkPipeline& pipeline)
{
	vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
}

void bindDescriptorSet(VkCommandBuffer& commandBuffer, VkPipelineLayout& pipelineLayout, VkDescriptorSet& descriptorSet)
{
	vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, pipelineLayout, 0u, 1u, &descriptorSet, 0u, nullptr);
}

bool bindBuffer(VkDevice& device, VkBuffer& buffer, VkDeviceMemory& deviceMemory)
{
	if (vkBindBufferMemory(device, buffer, deviceMemory, 0) != VK_SUCCESS)
	{
		std::cerr << "Could not bind buffer\n";
		return false;
	}

	return true;
}

void addCommands(VkCommandBuffer& commandBuffer, VkPipelineLayout& pipelineLayout, const void* pushConstants, unsigned int pushConstantsSize)
{
	vkCmdPushConstants(commandBuffer, pipelineLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0u, pushConstantsSize, pushConstants);
	vkCmdDispatch(commandBuffer, 1000, 1, 1);
}

bool endCommandBuffer(VkCommandBuffer& commandBuffer)
{
	if (vkEndCommandBuffer(commandBuffer) != VK_SUCCESS)
	{
		std::cerr << "Could not end command buffer\n";
		return false;
	}
	return true;
}

bool createFence(VkDevice& device, VkFence& fence)
{
	VkFenceCreateInfo fenceCreateInfo{};
	fenceCreateInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;

	if (vkCreateFence(device, &fenceCreateInfo, nullptr, &fence) != VK_SUCCESS)
	{
		std::cerr << "Could not create Fence\n";
		return false;
	}

	return true;
}

bool copyToBuffer(VkDevice& device, VkDeviceMemory& memory, void* input, uint32_t size)
{
	void* deviceAddress;
	if (vkMapMemory(device, memory, 0, size, 0, &deviceAddress) != VK_SUCCESS)
	{
		std::cerr << "Could not map memory\n";
		return false;
	}

	std::memcpy(deviceAddress, input, size);

	vkUnmapMemory(device, memory);

	return true;
}

bool copyFromBuffer(VkDevice& device, VkDeviceMemory& memory, void* output, uint32_t size)
{
	void* deviceAddress;
	if (vkMapMemory(device, memory, 0, size, 0, &deviceAddress) != VK_SUCCESS)
	{
		std::cerr << "Could not map memory\n";
		return false;
	}

	std::memcpy(output, deviceAddress, size);

	vkUnmapMemory(device, memory);

	return true;
}

bool compute(VkQueue& queue, VkCommandBuffer& commandBuffer, VkFence& fence)
{
	VkSubmitInfo submitInfo{};
	submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	submitInfo.commandBufferCount = 1;
	submitInfo.pCommandBuffers = &commandBuffer;

	// Sending commands to GPU
	if (vkQueueSubmit(queue, 1, &submitInfo, fence) != VK_SUCCESS)
	{
		std::cerr << "Failed to submit commands\n";
		return false;
	}

	return true;
}

bool waitForFence(VkDevice& device, VkFence& fence)
{
	uint32_t waitNs = 3u * 1000u * 1000u * 1000u;
	if (vkWaitForFences(device, 1u, &fence, VK_TRUE, waitNs) != VK_SUCCESS)
	{
		std::cerr << "Waiting too long\n";
		return false;
	}

	return true;
}

bool transferToLocalBuffer(VkDevice& device, VkCommandPool& commandPool, VkQueue& queue, VkBuffer& srcBuffer, VkBuffer& dstBuffer, unsigned int dataSize)
{
	VkCommandBuffer copyCmdsBuffer = VK_NULL_HANDLE;

	if (!createCommandBuffer(device, commandPool, copyCmdsBuffer))
	{
		std::cerr << "Could not create command buffer for Copying data between Transfer buffer and Destination Buffer\n";
		return false;
	}

	VkBufferCopy bufferCopy{};
	bufferCopy.size = dataSize;
	bufferCopy.dstOffset = 0u;
	bufferCopy.srcOffset = 0u;

	beginCommandBuffer(copyCmdsBuffer);
	vkCmdCopyBuffer(copyCmdsBuffer, srcBuffer, dstBuffer, 1u, &bufferCopy);
	endCommandBuffer(copyCmdsBuffer);

	VkSubmitInfo submitInfo{};
	submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
	submitInfo.commandBufferCount = 1u;
	submitInfo.pCommandBuffers = &copyCmdsBuffer;

	if (vkQueueSubmit(queue, 1u, &submitInfo, VK_NULL_HANDLE) != VK_SUCCESS)
	{
		std::cerr << "Could not submit commands for Copying data between Transfer buffer and Destination Buffer\n";
		return false;
	}
	
	if (vkQueueWaitIdle(queue) != VK_SUCCESS)
	{
		std::cerr << "Waiting too long for processing Copying data between Transfer buffer and Destination Buffer\n";
		return false;
	}

	vkFreeCommandBuffers(device, commandPool, 1u, &copyCmdsBuffer);

	return true;
}

bool copyToLocalBuffer(VkPhysicalDevice& physicalDevice, VkDevice& device, VkCommandPool &commandPool, VkQueue& queue, VkBuffer& dstBuffer, void* input, unsigned int inputSize)
{
	VkBuffer transferBuffer = VK_NULL_HANDLE;
	VkDeviceMemory transferDeviceMemory = VK_NULL_HANDLE;

	if (!createBuffer(physicalDevice, device, transferBuffer, transferDeviceMemory, inputSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT))
	{
		std::cerr << "Could not create Transfer Buffer\n";
		return false;
	}

	if (!bindBuffer(device, transferBuffer, transferDeviceMemory))
	{
		std::cerr << "Could not bind Transfer Buffer\n";
		return false;
	}

	if (!copyToBuffer(device, transferDeviceMemory, input, inputSize))
	{
		std::cerr << "Could not copy data to Transfer Buffer\n";
		return false;
	}

	if (!transferToLocalBuffer(device, commandPool, queue, transferBuffer, dstBuffer, inputSize))
	{
		std::cerr << "Could not transfer data from Transfer Buffer to Device Local Buffer\n";
		return false;
	}

	vkDestroyBuffer(device, transferBuffer, nullptr);
	vkFreeMemory(device, transferDeviceMemory, nullptr);

	return true;
}

int main() 
{
	struct Uniforms {
		float histMin = 0.0f;
		float histMax = 400.0f;
		uint32_t barsCount = 100u;
	} constexpr uniforms;

	constexpr uint32_t inputDataSize = 1000u * 1000u;
	constexpr uint32_t inputDataSizeMem = sizeof(std::array <uint32_t, inputDataSize>);
	constexpr uint32_t outputDataSize = uniforms.barsCount;
	std::array<uint32_t, inputDataSize> *inputData = new std::array<uint32_t, inputDataSize>;
	uint32_t outputDataCPU[outputDataSize];
	uint32_t outputData[outputDataSize];

	generateDataForHistogram(inputData->data(), 2000u, 500u, 10.0f, 3.0f, 14.0f, 5.0f, 0.0f, 60.0f);
	constexpr float histStep = (uniforms.histMax - uniforms.histMin) / static_cast<float>(uniforms.barsCount);

	auto t1 = std::chrono::high_resolution_clock::now();
	analyzeHistogram(inputData->data(), inputDataSize, outputDataCPU, uniforms.barsCount, uniforms.histMin, uniforms.histMax);
	auto t2 = std::chrono::high_resolution_clock::now();
	uint32_t sum = 0u;
	for (uint32_t i = 0u; i < uniforms.barsCount; ++i)
	{
		sum += outputDataCPU[i];
		std::cout << "Hist: " << static_cast<float>(i) * histStep << " = " << outputDataCPU[i] << std::endl;
	}
	std::cout << "Sum: " << sum << std::endl;

	for (unsigned int i = 0; i < outputDataSize; ++i)
	{
		outputData[i] = 0u;
	}

	VkInstance vkInstance = VK_NULL_HANDLE;
	VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
	VkDevice logicalDevice = VK_NULL_HANDLE;
	VkQueue computingQueue = VK_NULL_HANDLE;
	VkCommandPool commandPool = VK_NULL_HANDLE;
	VkCommandBuffer commandBuffer = VK_NULL_HANDLE;
	VkDescriptorSetLayout descriptorSetLayout = VK_NULL_HANDLE;
	VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
	VkPipeline pipeline = VK_NULL_HANDLE;
	VkDescriptorPool descriptorPool = VK_NULL_HANDLE;
	VkDescriptorSet descriptorSet = VK_NULL_HANDLE;
	VkBuffer inputBuffer = VK_NULL_HANDLE;
	VkDeviceMemory inputDeviceMemory = VK_NULL_HANDLE;
	VkBuffer outputBuffer = VK_NULL_HANDLE;
	VkDeviceMemory outputDeviceMemory = VK_NULL_HANDLE;
	uint32_t computingQueueFamilyIndex = 0u;
	VkFence fence = VK_NULL_HANDLE;

	// STAGE :::: Get Devices
	if (!createInstance(vkInstance))
	{
		return -1;
	}

	if (!getPhysicalDevice(vkInstance, physicalDevice))
	{
		return -1;
	}

	if (!prepareComputeDevice(physicalDevice, logicalDevice, computingQueue, computingQueueFamilyIndex))
	{
		return -1;
	}

	// STAGE :::: Configure Device
	if (!createCommandPool(logicalDevice, commandPool, computingQueueFamilyIndex))
	{
		return -1;
	}

	if (!createCommandBuffer(logicalDevice, commandPool, commandBuffer))
	{
		return -1;
	}

	if (!createDescriptorSetLayout(logicalDevice, descriptorSetLayout))
	{
		return -1;
	}

	// STAGE :::: Configure Pipeline
	if (!createPipelineLayout(logicalDevice, descriptorSetLayout, pipelineLayout, sizeof(uniforms)))
	{
		return -1;
	}

	if (!createPipeline(logicalDevice, pipelineLayout, pipeline))
	{
		return -1;
	}

	if (!createDescriptorPool(logicalDevice, descriptorPool))
	{
		return -1;
	}
	if (!createDescriptorSet(logicalDevice, descriptorPool, descriptorSetLayout, descriptorSet))
	{
		return -1;
	}

	// STAGE :::: Configure Memory
	if (!createBuffer(physicalDevice, logicalDevice, inputBuffer, inputDeviceMemory, inputDataSizeMem, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT))
	{
		return -1;
	}
	if (!createBuffer(physicalDevice, logicalDevice, outputBuffer, outputDeviceMemory, sizeof(outputData), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT))
	{
		return -1;
	}
	if (!bindBuffer(logicalDevice, inputBuffer, inputDeviceMemory))
	{
		return -1;
	}
	if (!bindBuffer(logicalDevice, outputBuffer, outputDeviceMemory))
	{
		return -1;
	}
	updateDescriptorSet(logicalDevice, descriptorSet, inputBuffer, inputDataSizeMem, outputBuffer, sizeof(outputData));

	// STAGE :::: Commands
	if (!copyToLocalBuffer(physicalDevice, logicalDevice, commandPool, computingQueue, inputBuffer, inputData->data(), inputDataSizeMem))
	{
		return -1;
	}
	//if (!copyToBuffer(logicalDevice, inputDeviceMemory, inputData->data(), inputDataSizeMem))
	//{
	//	return -1;
	//}
	if (!copyToBuffer(logicalDevice, outputDeviceMemory, outputData, sizeof(outputData)))
	{
		return -1;
	}

	if (!beginCommandBuffer(commandBuffer))
	{
		return -1;
	}
	bindPipeline(commandBuffer, pipeline);
	bindDescriptorSet(commandBuffer, pipelineLayout, descriptorSet);

	addCommands(commandBuffer, pipelineLayout, reinterpret_cast<const void *>(&uniforms), sizeof(uniforms));
	if (!endCommandBuffer(commandBuffer))
	{
		return -1;
	}

	if (!createFence(logicalDevice, fence))
	{
		return -1;
	}
	auto t3 = std::chrono::high_resolution_clock::now();
	if (!compute(computingQueue, commandBuffer, fence))
	{
		return -1;
	}
	if (!waitForFence(logicalDevice, fence))
	{
		return -1;
	}
	auto t4 = std::chrono::high_resolution_clock::now();

	if (!copyFromBuffer(logicalDevice, outputDeviceMemory, outputData, sizeof(outputData)))
	{
		return -1;
	}

	sum = 0u;
	for (unsigned int i = 0u; i < uniforms.barsCount; ++i)
	{
		sum += outputData[i];
		std::cout << "Hist: " << static_cast<float>(i) * histStep << " = " << outputData[i] << std::endl;
	}
	std::cout << "GPU Sum: " << sum << std::endl;

	auto cpuInterv = std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1);
	auto gpuInterv = std::chrono::duration_cast<std::chrono::microseconds>(t4 - t3);

	std::cout << "CPU time: " << cpuInterv.count() << std::endl;
	std::cout << "GPU time: " << gpuInterv.count() << std::endl;

	std::cout << "Success\n";
	// Stage :::: Destroy
	destroy(logicalDevice, fence);
	destroy(logicalDevice, pipelineLayout);
	destroy(logicalDevice, descriptorSetLayout);
	destroy(logicalDevice, pipeline);
	destroy(logicalDevice, commandPool);
	destroy(logicalDevice, descriptorPool);
	destroy(logicalDevice, inputBuffer, inputDeviceMemory);
	destroy(logicalDevice, outputBuffer, outputDeviceMemory);
	destroy(logicalDevice);

	return 0;
}