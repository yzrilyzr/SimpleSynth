#include <io/ByteArrayInputStream.cpp>

#include "Mixer.h"
#include "MixerSequence.h"
#include "SynthUtil.h"
#include "instrument/SimpleMIDIInstrument.h"
#include "jni.h"
#include "lang/Runtime.h"

using namespace yzrilyzr_simplesynth;
using namespace yzrilyzr_io;
using namespace yzrilyzr_util;
using namespace yzrilyzr_lang;

extern "C" JNIEXPORT jlong JNICALL Java_yzrilyzr_simplesynth_ntv_Mixer_constructor(JNIEnv *, jobject, jint bufferSize) {
    Mixer *mixer = new Mixer(bufferSize);
    mixer->setSynthMode(Mixer::MODE_THREAD_POOL, -1);
    mixer->getGlobalConfig().setInstrumentProvider(mksp<SimpleMIDIInstrument>());
    return reinterpret_cast<jlong>(mixer);
}
extern "C" JNIEXPORT void JNICALL Java_yzrilyzr_simplesynth_ntv_Mixer_destructor(JNIEnv *, jobject, jlong paramRegPtr) {
    Mixer *mixer = reinterpret_cast<Mixer *>(paramRegPtr);
    delete mixer;
}
extern "C" JNIEXPORT void JNICALL Java_yzrilyzr_simplesynth_ntv_Mixer_nSetSampleRate(JNIEnv *, jobject, jlong paramRegPtr, jint sr) {
    Mixer *mixer = reinterpret_cast<Mixer *>(paramRegPtr);
    mixer->setSampleRate(sr);
}

extern "C" JNIEXPORT jboolean JNICALL Java_yzrilyzr_simplesynth_ntv_Mixer_nHasData(JNIEnv *, jobject, jlong paramRegPtr) {
    Mixer *mixer = reinterpret_cast<Mixer *>(paramRegPtr);
    return mixer->hasData() ? JNI_TRUE : JNI_FALSE;
}
extern "C" JNIEXPORT jlong JNICALL Java_yzrilyzr_simplesynth_ntv_Mixer_nGetCurrentSampleIndex(JNIEnv *, jobject, jlong paramRegPtr) {
    Mixer *mixer = reinterpret_cast<Mixer *>(paramRegPtr);
    return mixer->getCurrentSampleIndex();
}

extern "C" JNIEXPORT void JNICALL Java_yzrilyzr_simplesynth_ntv_Mixer_nSendMIDIBytes(JNIEnv *, jobject, jlong paramRegPtr, jint b1, jint b2, jint b3) {
    Mixer *mixer = reinterpret_cast<Mixer *>(paramRegPtr);
    SynthUtil::sendMIDIBytes(mixer, b1 & 0xff, b2 & 0xff, b3 & 0xff);
}

extern "C" JNIEXPORT void JNICALL Java_yzrilyzr_simplesynth_ntv_Mixer_nMix(JNIEnv *, jobject, jlong paramRegPtr) {
    Mixer *mixer = reinterpret_cast<Mixer *>(paramRegPtr);
    mixer->mix();
}

extern "C" JNIEXPORT void JNICALL Java_yzrilyzr_simplesynth_ntv_Mixer_nGetBuffer(JNIEnv *env, jobject, jlong paramRegPtr, jdoubleArray ch1, jdoubleArray ch2) {
    Mixer *mixer = reinterpret_cast<Mixer *>(paramRegPtr);
    uint32_t limit = mixer->getBufferSize();

    // 检查数组长度
    // if(env->GetArrayLength(ch1) != limit || env->GetArrayLength(ch2) != limit){
    // 更好的异常抛出方式
    // jclass exClass=env->FindClass("java/lang/IllegalArgumentException");
    // env->ThrowNew(exClass, "Buffer length mismatch");
    // return;
    //}

    // 获取直接指针（避免拷贝）
    jdouble *nativeArray1 = static_cast<jdouble *>(env->GetPrimitiveArrayCritical(ch1, NULL));
    jdouble *nativeArray2 = static_cast<jdouble *>(env->GetPrimitiveArrayCritical(ch2, NULL));

    if (nativeArray1 == NULL || nativeArray2 == NULL) {
        // 处理内存不足情况
        if (nativeArray1) env->ReleasePrimitiveArrayCritical(ch1, nativeArray1, JNI_ABORT);
        if (nativeArray2) env->ReleasePrimitiveArrayCritical(ch2, nativeArray2, JNI_ABORT);
        return;
    }

    // 直接内存拷贝
    memcpy(nativeArray1, mixer->getOutput(0), limit * sizeof(jdouble));
    memcpy(nativeArray2, mixer->getOutput(1), limit * sizeof(jdouble));

    // 释放临界区数组
    env->ReleasePrimitiveArrayCritical(ch1, nativeArray1, 0);
    env->ReleasePrimitiveArrayCritical(ch2, nativeArray2, 0);
}

static std::unordered_map<jlong, u_sp<MixerSequence>> sequenceMap;

extern "C" JNIEXPORT jlong JNICALL Java_yzrilyzr_simplesynth_ntv_MixerSequence_constructor(JNIEnv *env, jobject, jint type, jbyteArray data) {
    jbyte *dataPtr = env->GetByteArrayElements(data, NULL);
    jsize length = env->GetArrayLength(data);
    UByteArray ba(length);
    memcpy(ba._array, dataPtr, length);
    env->ReleaseByteArrayElements(data, dataPtr, 0);
    u_sp<MixerSequence> seq = nullptr;
    ByteArrayInputStream bba(ba);
    if (type == 0)
        seq = SynthUtil::parseMIDI(bba);
    else if (type == 1)
        seq = SynthUtil::parseXM(bba);
    if (seq) {
        jlong handle = reinterpret_cast<jlong>(seq.get());
        sequenceMap[handle] = seq;
        return handle;
    }
    return 0;
}
extern "C" JNIEXPORT void JNICALL Java_yzrilyzr_simplesynth_ntv_MixerSequence_destructor(JNIEnv *, jobject, jlong paramRegPtr) { sequenceMap.erase(paramRegPtr); }

extern "C" JNIEXPORT void JNICALL Java_yzrilyzr_simplesynth_ntv_MixerSequence_nPost(JNIEnv *, jobject, jlong paramRegPtr, jlong mixerPtr) {
    u_sp<MixerSequence> seq = sequenceMap[paramRegPtr];
    Mixer *mixer = reinterpret_cast<Mixer *>(mixerPtr);
    seq->postToMixer(mixer, 0);
}