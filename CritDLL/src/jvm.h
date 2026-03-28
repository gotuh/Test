#pragma once

#include "jni.h"

namespace JVM
{
    typedef jint
    (*hJNI_GetCreatedJavaVMs)(JavaVM** vmBuf, jsize bufLen, jsize* nVMs);
    inline hJNI_GetCreatedJavaVMs oJNI_GetCreatedJavaVMs;

    /*
     * Returns the number of *declared* fields or methods.
     */
    typedef jint
    (*hJVM_GetClassFieldsCount)(JNIEnv* env, jclass cb);
    inline hJVM_GetClassFieldsCount oJVM_GetClassFieldsCount;

    typedef jint
    (*hJVM_GetClassMethodsCount)(JNIEnv* env, jclass cb);
    inline hJVM_GetClassMethodsCount oJVM_GetClassMethodsCount;

    /*
     * Returns the name of a given method in UTF format.
     * The result remains valid until JVM_ReleaseUTF is called.
     *
     * The caller must treat the string as a constant and not modify it
     * in any way.
     */
    typedef const char*
        (*hJVM_GetMethodIxNameUTF)(JNIEnv* env, jclass klass, jint index);
    inline hJVM_GetMethodIxNameUTF oJVM_GetMethodIxNameUTF;

    /*
     * Returns the signature of the method referred to at a given constant pool
     * index.
     *
     * The result is in UTF format and remains valid until JVM_ReleaseUTF
     * is called.
     *
     * The caller must treat the string as a constant and not modify it
     * in any way.
     */
    typedef const char*
        (*hJVM_GetMethodIxSignatureUTF)(JNIEnv* env, jclass cb, jint index);
    inline hJVM_GetMethodIxSignatureUTF oJVM_GetMethodIxSignatureUTF;

}

