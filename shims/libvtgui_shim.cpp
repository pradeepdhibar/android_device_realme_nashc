//
// SPDX-FileCopyrightText: 2026 The LineageOS Project
// SPDX-License-Identifier: Apache-2.0
//

#include <cstddef>
#include <cstdint>
#include <dlfcn.h>

extern "C" int __android_log_print(int prio, const char* tag, const char* fmt, ...);

namespace android {

class RefBase {
public:
    RefBase();
    void incStrong(const void* id) const;
    void decStrong(const void* id) const;

protected:
    virtual ~RefBase();
    virtual void onFirstRef();
    virtual void onLastStrongRef(const void* id);
    virtual bool onIncStrongAttempted(uint32_t flags, const void* id);
    virtual void onLastWeakRef(const void* id);

private:
    void* mRefs;
};

}  // namespace android

namespace {

void* get_libgui() {
    static void* handle = nullptr;
    if (!handle) {
        handle = dlopen("libgui.so", RTLD_LAZY | RTLD_NOLOAD);
        if (!handle) {
            handle = dlopen("libgui.so", RTLD_LAZY);
        }
    }
    return handle;
}

template <typename Fn>
inline Fn a16_vcall(void* obj, size_t offset) {
    void** vtbl = *reinterpret_cast<void***>(obj);
    return reinterpret_cast<Fn>(vtbl[offset / sizeof(void*)]);
}

// Android 12 IGraphicBufferConsumer (virtual RefBase) -> Android 16 BufferQueueConsumer adapter
class CompatBufferQueueConsumer : public virtual android::RefBase {
public:
    explicit CompatBufferQueueConsumer(void* realConsumer) : mReal(realConsumer) {}

    virtual ~CompatBufferQueueConsumer() {
        if (mReal) {
            // Android 16 BufferQueueConsumer inherits non-virtually from RefBase at offset 0
            reinterpret_cast<android::RefBase*>(mReal)->decStrong(&mReal);
            mReal = nullptr;
        }
    }

    virtual void* getInterfaceDescriptor() const { return nullptr; }
    virtual void* onAsBinder() { return nullptr; }

    virtual int32_t acquireBuffer(void* outBuffer, int64_t expectedPresent, uint64_t maxFrameNumber) {
        if (!mReal) return -19;
        using Fn = int32_t (*)(void*, void*, int64_t, uint64_t);
        int32_t res = a16_vcall<Fn>(mReal, 0x30)(mReal, outBuffer, expectedPresent, maxFrameNumber);
        if (res == 0 && outBuffer) {
            auto* b = reinterpret_cast<uint8_t*>(outBuffer);
            uint64_t frameNum = *reinterpret_cast<uint64_t*>(b + 0xa8);
            int32_t slot = *reinterpret_cast<int32_t*>(b + 0xb0);
            uint8_t droppable = b[0xb4];
            uint8_t acqCalled = b[0xb5];
            uint8_t transInv = b[0xb6];
            *reinterpret_cast<uint64_t*>(b + 0x98) = frameNum;
            *reinterpret_cast<int32_t*>(b + 0xa0) = slot;
            b[0xa4] = droppable;
            b[0xa5] = acqCalled;
            b[0xa6] = transInv;
        }
        return res;
    }

    virtual int32_t detachBuffer(int slot) {
        if (!mReal) return -19;
        using Fn = int32_t (*)(void*, int);
        return a16_vcall<Fn>(mReal, 0x38)(mReal, slot);
    }

    virtual int32_t attachBuffer(int* outSlot, const void* buffer) {
        if (!mReal) return -19;
        using Fn = int32_t (*)(void*, int*, const void*);
        return a16_vcall<Fn>(mReal, 0x40)(mReal, outSlot, buffer);
    }

    virtual int32_t releaseBuffer(int buf, uint64_t frameNumber, void* display, void* fence,
                                  const void* releaseFence) {
        if (!mReal) return -19;
        using Fn = int32_t (*)(void*, int, uint64_t, const void*, void*, void*);
        return a16_vcall<Fn>(mReal, 0xe8)(mReal, buf, frameNumber, releaseFence, display, fence);
    }

    virtual int32_t consumerConnect(const void* consumerListener, bool controlledByApp) {
        if (!mReal) return -19;
        using Fn = int32_t (*)(void*, const void*, bool);
        return a16_vcall<Fn>(mReal, 0xf0)(mReal, consumerListener, controlledByApp);
    }

    virtual int32_t consumerDisconnect() {
        if (!mReal) return -19;
        using Fn = int32_t (*)(void*);
        return a16_vcall<Fn>(mReal, 0xf8)(mReal);
    }

    virtual int32_t getReleasedBuffers(uint64_t* slotMask) {
        if (!mReal) return -19;
        using Fn = int32_t (*)(void*, uint64_t*);
        return a16_vcall<Fn>(mReal, 0x60)(mReal, slotMask);
    }

    virtual int32_t setDefaultBufferSize(uint32_t width, uint32_t height) {
        if (!mReal) return -19;
        using Fn = int32_t (*)(void*, uint32_t, uint32_t);
        return a16_vcall<Fn>(mReal, 0x70)(mReal, width, height);
    }

    virtual int32_t setMaxBufferCount(int bufferCount) {
        if (!mReal) return -19;
        using Fn = int32_t (*)(void*, int);
        return a16_vcall<Fn>(mReal, 0x80)(mReal, bufferCount);
    }

    virtual int32_t setMaxAcquiredBufferCount(int maxAcquiredBuffers) {
        if (!mReal) return -19;
        using Fn = int32_t (*)(void*, int);
        return a16_vcall<Fn>(mReal, 0x88)(mReal, maxAcquiredBuffers);
    }

    virtual int32_t setConsumerName(const void* name) {
        if (!mReal) return -19;
        using Fn = int32_t (*)(void*, const void*);
        return a16_vcall<Fn>(mReal, 0x98)(mReal, name);
    }

    virtual int32_t setDefaultBufferFormat(int32_t defaultFormat) {
        if (!mReal) return -19;
        using Fn = int32_t (*)(void*, int32_t);
        return a16_vcall<Fn>(mReal, 0xa0)(mReal, defaultFormat);
    }

    virtual int32_t setDefaultBufferDataSpace(int32_t defaultDataSpace) {
        if (!mReal) return -19;
        using Fn = int32_t (*)(void*, int32_t);
        return a16_vcall<Fn>(mReal, 0xa8)(mReal, defaultDataSpace);
    }

    virtual int32_t setConsumerUsageBits(uint64_t usage) {
        if (!mReal) return -19;
        using Fn = int32_t (*)(void*, uint64_t);
        return a16_vcall<Fn>(mReal, 0xb0)(mReal, usage);
    }

    virtual int32_t setConsumerIsProtected(bool isProtected) {
        if (!mReal) return -19;
        using Fn = int32_t (*)(void*, bool);
        return a16_vcall<Fn>(mReal, 0xb8)(mReal, isProtected);
    }

    virtual int32_t setTransformHint(uint32_t hint) {
        if (!mReal) return -19;
        using Fn = int32_t (*)(void*, uint32_t);
        return a16_vcall<Fn>(mReal, 0xc0)(mReal, hint);
    }

    virtual int32_t getSidebandStream(void* outStream) const {
        if (!mReal) return -19;
        using Fn = int32_t (*)(void*, void*);
        return a16_vcall<Fn>(mReal, 0xc8)(mReal, outStream);
    }

    virtual int32_t getOccupancyHistory(bool forceFlush, void* outHistory) {
        if (!mReal) return -19;
        using Fn = int32_t (*)(void*, bool, void*);
        return a16_vcall<Fn>(mReal, 0xd0)(mReal, forceFlush, outHistory);
    }

    virtual int32_t discardFreeBuffers() {
        if (!mReal) return -19;
        using Fn = int32_t (*)(void*);
        return a16_vcall<Fn>(mReal, 0xd8)(mReal);
    }

    virtual int32_t dumpState(const void* prefix, void* result) const {
        if (!mReal) return -19;
        using Fn = int32_t (*)(void*, const void*, void*);
        return a16_vcall<Fn>(mReal, 0xe0)(mReal, prefix, result);
    }

private:
    void* mReal;
};

}  // namespace

extern "C" void vt_shim_createBufferQueue(
        void* outProducer, void** outConsumer, bool consumerIsSurfaceFlinger) {
    static auto real_fn = reinterpret_cast<void (*)(void*, void**, bool)>(dlsym(
        get_libgui(),
        "_ZN7android11BufferQueue17createBufferQueueEPNS_2spINS_22IGraphicBufferProducerEEEPNS1_INS_22IGraphicBufferConsumerEEEb"));
    if (!real_fn) {
        __android_log_print(6, "libvtgui_shim", "createBufferQueue dlsym failed: %s", dlerror());
        return;
    }

    void* realConsumer = nullptr;
    real_fn(outProducer, &realConsumer, consumerIsSurfaceFlinger);
    if (!outConsumer) {
        if (realConsumer) {
            reinterpret_cast<android::RefBase*>(realConsumer)->decStrong(&realConsumer);
        }
        return;
    }

    CompatBufferQueueConsumer* compat =
        realConsumer ? new CompatBufferQueueConsumer(realConsumer) : nullptr;
    if (compat) {
        compat->incStrong(outConsumer);
    }

    void* old = *outConsumer;
    if (old) {
        void* vtbl = *reinterpret_cast<void**>(old);
        ptrdiff_t vbase_off = *reinterpret_cast<ptrdiff_t*>(reinterpret_cast<uint8_t*>(vtbl) - 24);
        reinterpret_cast<android::RefBase*>(reinterpret_cast<uint8_t*>(old) + vbase_off)
            ->decStrong(outConsumer);
    }
    *outConsumer = compat;
}
