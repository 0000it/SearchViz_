#include "randomdatagenerator.h"

#include <algorithm>
#include <random>

QVector<int> RandomDataGenerator::generate(int count, int minValue, int maxValue)
{
    QVector<int> data;

    if (count <= 0) {
        return data;
    }

    if (minValue > maxValue) {
        std::swap(minValue, maxValue);
    }

    data.reserve(count);

    std::random_device rd;
    std::mt19937 generator(rd());
    std::uniform_int_distribution<int> distribution(minValue, maxValue);

    for (int i = 0; i < count; ++i) {
        data.append(distribution(generator));
    }

    return data;
}

