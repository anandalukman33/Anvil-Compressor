package park.yasha.anvilcompressor.core

object NativeCompressor {
    init {
        System.loadLibrary("native-compressor")
    }

    interface ProgressListener {
        fun onProgress(percentage: Int)
    }

    private var listener: ProgressListener? = null

    fun setProgressListener(progressListener: ProgressListener?) {
        listener = progressListener
    }

    // Called from C++ native layer via JNI
    @JvmStatic
    fun onNativeProgress(percentage: Int) {
        listener?.onProgress(percentage)
    }

    external fun getWebpVersion(): String

    // Core NDK compression bypassing JVM heap to prevent OOM
    external fun compressImage(
        sourceFd: Int, 
        destFd: Int, 
        quality: Int, 
        lossless: Boolean
    ): Boolean
}
