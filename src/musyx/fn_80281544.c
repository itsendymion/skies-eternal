typedef struct MusyxVector {
    float x;
    float y;
    float z;
} MusyxVector;

extern double __frsqrte(double value);

static inline float vector_sqrt(float value)
{
    volatile float result;

    if (value > 0.0f) {
        double estimate = __frsqrte((double)value);
        estimate = 0.5 * estimate *
                   (3.0 -
                    estimate * estimate * value);
        estimate = 0.5 * estimate *
                   (3.0 -
                    estimate * estimate * value);
        estimate = 0.5 * estimate *
                   (3.0 -
                    estimate * estimate * value);
        result = (float)(value * estimate);
        return result;
    }
    return value;
}

float fn_80281544(MusyxVector *vector)
{
    float length =
        vector_sqrt(vector->x * vector->x +
                    vector->y * vector->y +
                    vector->z * vector->z);

    vector->x /= length;
    vector->y /= length;
    vector->z /= length;
    return length;
}
