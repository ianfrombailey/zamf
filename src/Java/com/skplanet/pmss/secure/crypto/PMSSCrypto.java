package com.skplanet.pmss.secure.crypto;

import com.skplanet.pmss.secure.device.PMSSDeviceManager;
import java.security.InvalidKeyException;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import javax.crypto.Cipher;
import javax.crypto.NoSuchPaddingException;
import javax.crypto.spec.SecretKeySpec;

public class PMSSCrypto {
    private byte[] mKey;
    private final String mVer;

    public PMSSCrypto(PMSSDeviceManager pMSSDeviceManager) {
        this(pMSSDeviceManager, "");
    }

    public PMSSCrypto(PMSSDeviceManager pMSSDeviceManager, String str) {
        this(pMSSDeviceManager, str.getBytes());
    }

    public PMSSCrypto(PMSSDeviceManager pMSSDeviceManager, byte[] bArr) {
        this.mVer = "1.0.0";
        this.mKey = new byte[bArr.length];
        System.arraycopy(bArr, 0, this.mKey, 0, bArr.length);
    }

    // aes keyed by the md5 of the device key; null if the provider can't make it.
    public Cipher getDeviceKeyCipherInstance(int i) {
        Cipher cipher = null;
        try {
            SecretKeySpec secretKeySpec = new SecretKeySpec(MessageDigest.getInstance("MD5").digest(this.mKey), "AES");
            cipher = Cipher.getInstance("AES");
            cipher.init(i, secretKeySpec);
        } catch (InvalidKeyException e) {
            e.printStackTrace();
        } catch (NoSuchAlgorithmException e) {
            e.printStackTrace();
        } catch (NoSuchPaddingException e) {
            e.printStackTrace();
        }
        return cipher;
    }

    String getVersion() {
        return "1.0.0";
    }
}
