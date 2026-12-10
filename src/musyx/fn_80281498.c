void fn_80281498(float *matrix, float *vector, float *out) {
    out[0] = matrix[9] +
             ((matrix[2] * vector[2]) +
              ((matrix[0] * vector[0]) + (matrix[1] * vector[1])));
    out[1] = matrix[10] +
             ((matrix[5] * vector[2]) +
              ((matrix[3] * vector[0]) + (matrix[4] * vector[1])));
    out[2] = matrix[11] +
             ((matrix[8] * vector[2]) +
              ((matrix[6] * vector[0]) + (matrix[7] * vector[1])));
}
