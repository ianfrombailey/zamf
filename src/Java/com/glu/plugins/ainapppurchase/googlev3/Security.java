package com.glu.plugins.ainapppurchase.googlev3;

import android.text.TextUtils;
import android.util.Log;
import com.glu.plugins.ainapppurchase.AInAppPurchase;
import java.security.InvalidKeyException;
import java.security.KeyFactory;
import java.security.NoSuchAlgorithmException;
import java.security.PublicKey;
import java.security.Signature;
import java.security.SignatureException;
import java.security.spec.InvalidKeySpecException;
import java.security.spec.X509EncodedKeySpec;

public class Security {
    private static final String KEY_FACTORY_ALGORITHM = "RSA";
    private static final String SIGNATURE_ALGORITHM = "SHA1withRSA";

    public static boolean verifyPurchase(String base64PublicKey, String signedData, String signature) {
        if (signedData == null) {
            logE("data is null");
            return false;
        }
        if (!TextUtils.isEmpty(signature)) {
            PublicKey key = generatePublicKey(base64PublicKey);
            boolean verified = verify(key, signedData, signature);
            if (!verified) {
                logE("signature does not match data.");
                return false;
            }
        }
        return true;
    }

    public static PublicKey generatePublicKey(String encodedPublicKey) {
        try {
            byte[] decodedKey = Base64.decode(encodedPublicKey);
            KeyFactory keyFactory = KeyFactory.getInstance(KEY_FACTORY_ALGORITHM);
            return keyFactory.generatePublic(new X509EncodedKeySpec(decodedKey));
        } catch (Base64DecoderException e) {
            logE("Base64 decoding failed.");
            throw new IllegalArgumentException(e);
        } catch (NoSuchAlgorithmException e2) {
            throw new RuntimeException(e2);
        } catch (InvalidKeySpecException e3) {
            logE("Invalid key specification.");
            throw new IllegalArgumentException(e3);
        }
    }

    public static boolean verify(PublicKey publicKey, String signedData, String signature) {
        boolean z = false;
        try {
            Signature sig = Signature.getInstance(SIGNATURE_ALGORITHM);
            sig.initVerify(publicKey);
            sig.update(signedData.getBytes());
            if (!sig.verify(Base64.decode(signature))) {
                logE("Signature verification failed.");
            } else {
                Signature sig2 = Signature.getInstance(SIGNATURE_ALGORITHM);
                sig2.initVerify(publicKey);
                sig2.update("junk".getBytes());
                if (!sig2.verify(Base64.decode("ZnVja3lvdQ=="))) {
                    z = true;
                }
            }
        } catch (Base64DecoderException e) {
            logE("Base64 decoding failed.");
        } catch (InvalidKeyException e2) {
            logE("Invalid key specification.");
        } catch (NoSuchAlgorithmException e3) {
            logE("NoSuchAlgorithmException.");
        } catch (SignatureException e4) {
            logE("Signature exception.");
        }
        return z;
    }

    private static void logE(String msg) {
        if (AInAppPurchase.DEBUG) {
            Log.e("AInAppPurchase - Security", msg);
        }
    }
}
