package com.jirbo.adcolony;

import java.io.InputStream;
import java.io.PrintStream;
import java.net.Socket;

class HTTPRequest {
    HTTPRequest() {
    }

    static String post(String url, String message, String encoding) {
        String host = url;
        try {
            String path = "";
            if (url.toLowerCase().startsWith("http://")) {
                url = url.substring(7);
            }
            int i = url.indexOf(47);
            if (i != -1) {
                path = url.substring(i);
                host = url.substring(0, i);
            }
            Socket socket = new Socket(host, 80);
            socket.setSoTimeout(30000);
            PrintStream out = new PrintStream(socket.getOutputStream());
            InputStream in = socket.getInputStream();
            out.print("POST " + path + " HTTP/1.1\r\nHost: " + host + "\r\n" + "Content-Type: " + encoding + "\r\n" + "Content-Length: " + (message.length() + 4) + "\r\n\r\n" + message + "\r\n\r\n");
            out.flush();
            StringBuilder buffer = new StringBuilder();
            for (int ch = in.read(); ch != -1; ch = in.read()) {
                buffer.append((char) ch);
                if (buffer.length() >= 4 && buffer.indexOf("\r\n\r\n", buffer.length() - 4) >= 0) {
                    break;
                }
            }
            String header = buffer.toString();
            int content_length = -1;
            int i1 = header.indexOf("Content-Length:");
            if (i1 >= 0) {
                int i2 = i1 + "Content-Length:".length();
                int i3 = header.indexOf("\r\n", i2);
                String length_str = header.substring(i2, i3);
                while (length_str.charAt(0) == ' ') {
                    length_str = length_str.substring(1);
                }
                while (length_str.charAt(length_str.length() - 1) == ' ') {
                    length_str = length_str.substring(0, length_str.length() - 1);
                }
                content_length = Integer.parseInt(length_str);
            } else {
                AdColony.logError("Missing Content-Length in response header (" + url + ").");
            }
            StringBuilder buffer2 = new StringBuilder();
            while (content_length != 0) {
                int ch2 = in.read();
                if (ch2 == -1) {
                    break;
                }
                buffer2.append((char) ch2);
                if (content_length > 0) {
                    content_length--;
                }
            }
            socket.close();
            return buffer2.toString();
        } catch (Exception err) {
            AdColony.logError("HTTP POST failed:");
            AdColony.logError(err.toString());
            return "ERROR";
        }
    }
}
