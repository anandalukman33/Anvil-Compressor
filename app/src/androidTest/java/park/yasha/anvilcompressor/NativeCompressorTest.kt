package park.yasha.anvilcompressor

import android.graphics.Bitmap
import android.graphics.Color
import android.os.ParcelFileDescriptor
import androidx.test.ext.junit.runners.AndroidJUnit4
import androidx.test.platform.app.InstrumentationRegistry
import park.yasha.anvilcompressor.core.NativeCompressor
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertTrue
import org.junit.Test
import org.junit.runner.RunWith
import java.io.File
import java.io.FileOutputStream

@RunWith(AndroidJUnit4::class)
class NativeCompressorTest {

    @Test
    fun testGetWebpVersion() {
        val version = NativeCompressor.getWebpVersion()
        assertNotNull("Version string should not be null", version)
        assertTrue("Version string should not be empty", version.isNotEmpty())
        assertTrue("Version should start with 1 (major version)", version.startsWith("1."))
    }

    @Test
    fun testImageCompression() {
        val context = InstrumentationRegistry.getInstrumentation().targetContext
        
        // Solid red bitmap for mock compression test
        val bitmap = Bitmap.createBitmap(128, 128, Bitmap.Config.ARGB_8888)
        bitmap.eraseColor(Color.RED)
        
        val sourceFile = File(context.cacheDir, "mock_source.png")
        FileOutputStream(sourceFile).use { out ->
            bitmap.compress(Bitmap.CompressFormat.PNG, 100, out)
        }
        assertTrue("Source file should exist", sourceFile.exists())
        
        val destFile = File(context.cacheDir, "mock_dest.webp")
        if (destFile.exists()) {
            destFile.delete()
        }

        val sourcePfd = ParcelFileDescriptor.open(sourceFile, ParcelFileDescriptor.MODE_READ_ONLY)
        val destPfd = ParcelFileDescriptor.open(destFile, ParcelFileDescriptor.MODE_CREATE or ParcelFileDescriptor.MODE_WRITE_ONLY)

        var progressTriggered = false
        var lastProgress = 0
        
        NativeCompressor.setProgressListener(object : NativeCompressor.ProgressListener {
            override fun onProgress(percentage: Int) {
                progressTriggered = true
                lastProgress = percentage
            }
        })

        val success = NativeCompressor.compressImage(
            sourceFd = sourcePfd.fd,
            destFd = destPfd.fd,
            quality = 85,
            lossless = false
        )

        sourcePfd.close()
        destPfd.close()

        assertTrue("Compression JNI call should return true", success)
        assertTrue("Destination file should exist", destFile.exists())
        assertTrue("Destination file should have compressed data", destFile.length() > 0)
        
        val originalSize = sourceFile.length()
        val compressedSize = destFile.length()
        assertTrue("Compressed size should be smaller than original", compressedSize < originalSize)

        assertTrue("Progress listener should have been triggered", progressTriggered)
        assertTrue("Progress should be at least initiated", lastProgress >= 0)

        sourceFile.delete()
        destFile.delete()
    }
}