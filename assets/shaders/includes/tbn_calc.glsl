//World-space orthonormal tangent basis. N: normalized world-space normal;
//tangent/bitangent: object-space vectors (already skinned for animated meshes).
mat3 CalcTBN(vec3 N, vec3 tangent, vec3 bitangent, mat3 modelRotation)
{
    vec3 T = normalize(modelRotation * tangent);
    T = normalize(T - dot(T, N) * N);   // Gram-Schmidt: the basis stays orthonormal after the transform
    float handedness = dot(cross(N, T), modelRotation * bitangent) < 0.0 ? -1.0 : 1.0;   // mirrored UVs
    return mat3(T, cross(N, T) * handedness, N);
}