#pragma once
#include <random>
#include <iostream>

void generateDataForHistogram(uint32_t inputData[], uint32_t inputSizeX, uint32_t inputSizeY, float meanA, float stdvA, float meanB, float stdvB, float minC, float maxC)
{
	std::random_device rd;
	std::mt19937 gen(rd());

	std::normal_distribution<float> distA(meanA, stdvA);
	std::normal_distribution<float> distB(meanB, stdvB);
	std::uniform_real_distribution<float> distC(minC, maxC);

	for (uint32_t i = 0u; i < inputSizeX; ++i)
	{
		float valueA = distA(gen);
		
		for (uint32_t j = 0u; j < inputSizeY; ++j)
		{
			float valueB = distB(gen);
			float valueC = distC(gen);

			inputData[i * inputSizeY + j] = static_cast<uint32_t>(std::clamp(valueA * valueB + valueC, 0.0f, 10000.0f));
		}
	}
}

void analyzeHistogram(uint32_t inputData[], uint32_t inputSize, uint32_t outputData[], uint32_t barsCount, float minValue, float maxValue)
{
	float step = (maxValue - minValue) / static_cast<float>(barsCount);

	for (uint32_t i = 0u; i < barsCount; ++i)
	{
		outputData[i] = 0u;
	}

	for (uint32_t i = 0u; i < inputSize; ++i)
	{
		float fj = std::max(static_cast<float>((inputData[i] - minValue)) / step, 0.0f);
		uint32_t j = static_cast<uint32_t>(fj);

		if (j >= barsCount)
		{
			j = barsCount - 1u;
		}

		outputData[j] += 1u;
	}
}