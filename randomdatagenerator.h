#ifndef RANDOMDATAGENERATOR_H
#define RANDOMDATAGENERATOR_H

#include <QVector>

class RandomDataGenerator
{
public:
    static QVector<int> generate(int count, int minValue = 10, int maxValue = 999);
};

#endif // RANDOMDATAGENERATOR_H

