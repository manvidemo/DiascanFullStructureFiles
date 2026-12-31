#include <Arduino.h>
#include <WiFi.h>
#include "esp_https_server.h"

// TEMPORARY TEST CERTIFICATE ONLY.
// This self-signed certificate is for testing HTTPS on 192.168.4.1.
// It is NOT trusted by phones automatically and is NOT for production.

const char* ssid = "DiaScan-Network";
const char* password = ""; // Open Wi-Fi network, for this test only

static const char server_cert[] = R"CERT(
-----BEGIN CERTIFICATE-----
MIIDHjCCAgagAwIBAgIUeW6kiZNfiYvprWicmNA4OAw4zscwDQYJKoZIhvcNAQEL
BQAwFjEUMBIGA1UEAwwLMTkyLjE2OC40LjEwHhcNMjYxMTIyMTA1NTMwWhcNMjYx
MjIyMTA1NTMwWjAWMRQwEgYDVQQDDAsxOTIuMTY4LjQuMTCCASIwDQYJKoZIhvcN
AQEBBQADggEPADCCAQoCggEBAI2l9CWWPJOyE3XOdMad3zxgrr6Cy8fiOnICK6s0
Gd+UqFQY9++BRX8tFB05Bfu0d3UR8Zw9Cg6jXnsZBOiIzcl+6QDWTmotNTT98Gl0
BvrSbX2YRkiGzN97/hA7ewxIDGOE+rckhLqMbNN3+t5pU091M9DOdd50LRdx4aux
Y+OzGfUw1xsz9WMg7QJ+ehPFOVY/FsRaWg0NT1vZcXMIRMw7CHJOEEk0r4UNqRr3
UAZN6bSBepyvj3L49o7k+rHnuchCw0xJmpGHLhkJajgY9vkLhReayrU1AVpfAKdt
HFrVyKColzrFg2eeFY5E4sFbGuDN4vKO86Nrk1ofThfZ6dUCAwEAAaNkMGIwHQYD
VR0OBBYEFBHwBt1Masn9OTqc8ZwBPwV0vTQQMB8GA1UdIwQYMBaAFBHwBt1Masn9
OTqc8ZwBPwV0vTQQMA8GA1UdEwEB/wQFMAMBAf8wDwYDVR0RBAgwBocEwKgEATAN
BgkqhkiG9w0BAQsFAAOCAQEALtLONr4gdboCXRLhMyKBYQNZziHK7Xa0UxQFgBQd
m8vDiHSeJNAsyV7YInJV+OyhyY27CtQb3oVPF6ccuizexBdiz6RPptqpHPnNbMH5
eFo5V99xQ4Mu5XgYIZVoox0iT8kbYlNVVl++yyP836xAutb+RajOgThMIfZSZGbY
12UgZxNvm9Ow7yJ8KP8fSy48b3eByUYXsd17yBb8WvxMblCjM1EfVN7Xtz+I/8yQ
pNg1ioNc+/lhnsl/MSm6wfNYOJUJq1HZm36n1CzvugJeNVaxX3Ihb50LLtbf6fll
WjJ+y7aFQnu+uqMcOvU2VzO6filzIFDvJ3LOs1Q+aVHTSg==
-----END CERTIFICATE-----
)CERT";

static const char server_key[] = R"KEY(
-----BEGIN PRIVATE KEY-----
MIIEvgIBADANBgkqhkiG9w0BAQEFAASCBKgwggSkAgEAAoIBAQCNpfQlljyTshN1
znTGnd88YK6+gsvH4jpyAiurNBnflKhUGPfvgUV/LRQdOQX7tHd1EfGcPQoOo157
GQToiM3JfukA1k5qLTU0/fBpdAb60m19mEZIhszfe/4QO3sMSAxjhPq3JIS6jGzT
d/reaVNPdTPQznXedC0XceGrsWPjsxn1MNcbM/VjIO0CfnoTxTlWPxbEWloNDU9b
2XFzCETMOwhyThBJNK+FDaka91AGTem0gXqcr49y+PaO5Pqx57nIQsNMSZqRhy4Z
CWo4GPb5C4UXmsq1NQFaXwCnbRxa1cigqJc6xYNnnhWOROLBWxrgzeLyjvOja5Na
H04X2enVAgMBAAECggEADh9LlivCYl9QvWAWGG9JAHYLNgdIVediOFerDuik47uo
hKnwnjpfOWy/IqK6y/uUJWHimtcjF46GLvOxn5V0HvC+Pk0fiEp1kZD31SuyPnOY
Yvs5lqWJ64YrMGcdv323bnylmnjTmt3BQ9wkcORDYBqpTdonukQO8tVx0HJhKSRe
H1X9T4ITfaLN4pvIEk4lmWKw2oZVcxxE9FY3vsyS2vdpCBlhwsVWkOienjwyhy2E
TJNKQiTlH5gFgCv3mqXRPGTpdaKj5S4g7nyF47NLNtZvltZDXb7U6wwHH9Veygsf
NP3EpWLyVjH1g8X1zHBoE3FmLryBZPhJpaLg+NjWQQKBgQDINEvwbbgu4KUq+//M
VZuyn+ncUtauOEHkSePv1U6c9EjvmclmNZhUYZATWXLiXsF6iSPwyu6AKeL1D+WW
9uSIT7VFWRGqwaEqyPKWC23KH3TXgHClOWROQlUxp/mvq0psMsofocSbn6q6s+pI
MX59BS/TJGmoM2cXSflJkDcKrQKBgQC1H/CNIfMT3JXKvwtOnHWJ3WxBrubL+vd0
Ita1Nw/dTXlseXO+hby+kSWvMHEzTR7AbKeiNhZX58wR8ah/chUkYGmH4VlCBKIm
PK1rtnTWGdth7ID161AV/PefXF2dwvshf55OGa+AOT8jxtzuoDsZC2/sOYylQgh0
73O58UWoyQKBgHCbabM8I4LKfFxnDYPjCwY3iBSSy4mGvxkmrnxxoBwMExIhj/Rb
ZOjhT2Zyw3msDmtbw8lmeyu/Y5avcFWvXO+G1dDBvnwrGPm1uSzIFOLBOrkT10g3
tcGG8eBSONCkKeId1y5fkPRvpFoLZFVi8WBkkHfUXVFsSCoDQ6Iq6aqpAoGBAKqA
R5TDuawfwU5bKwy0Uh0WuDrYp2CrflfwF8f87k04Ci6n4eIeyP9naV8SLe3KEkG3
xtH3Mm9LwBnAMArQ3MAilhUYeEqiS/XMtr+nwTJuosr6tKdK/VfFi2CTtXi2PGtb
VC1XFpOQ0DQglod3hEpeLtzji9dhYs6ZPopyak2pAoGBAIbln/GuwDM+Kf6WTbR2
4zFtVJEy2QQ0eUlsrVDpzSmV0zB3a5VXJhELKO8QlyURNoXJHTmixXdnOUEUojbX
Y5CDbpP5i+hfjSndJv6KY8+B8qs0wHtLjzqSTeMMdAegU/BgegLyWuY/PJztgTvC
soaCudRFYuL9O5OgYqNerlAI
-----END PRIVATE KEY-----
)KEY";

httpd_handle_t https_server = NULL;

esp_err_t handle_root(httpd_req_t *req) {
  const char page[] = R"HTML(
<!doctype html>
<html lang="en">
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>DIASCAN HTTPS Test</title>
</head>
<body style="font-family:system-ui;padding:20px">
  <h2>DIASCAN HTTPS Test</h2>
  <p id="secure">Checking secure context...</p>
  <p id="api">Checking camera API...</p>
  <p id="result">Camera test not started.</p>
  <button id="start">Test camera</button>
  <p><video id="video" autoplay playsinline style="width:100%;max-width:400px"></video></p>
  <script>
    document.getElementById('secure').textContent =
      'Secure context: ' + window.isSecureContext;
    document.getElementById('api').textContent =
      'Camera API: ' + !!(navigator.mediaDevices && navigator.mediaDevices.getUserMedia);

    document.getElementById('start').addEventListener('click', async () => {
      const result = document.getElementById('result');
      if (!navigator.mediaDevices || !navigator.mediaDevices.getUserMedia) {
        result.textContent = 'Camera API unavailable in this page context.';
        return;
      }
      try {
        const stream = await navigator.mediaDevices.getUserMedia({video: true});
        document.getElementById('video').srcObject = stream;
        result.textContent = 'Camera working!';
      } catch (error) {
        result.textContent = 'Camera error: ' + error.name + ' - ' + error.message;
      }
    });
  </script>
</body>
</html>
)HTML";
  httpd_resp_set_type(req, "text/html; charset=utf-8");
  return httpd_resp_send(req, page, HTTPD_RESP_USE_STRLEN);
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  WiFi.mode(WIFI_AP);
  IPAddress local_ip(192, 168, 4, 1);
  IPAddress gateway(192, 168, 4, 1);
  IPAddress subnet(255, 255, 255, 0);
  WiFi.softAPConfig(local_ip, gateway, subnet);
  WiFi.softAP(ssid, password);

  Serial.print("AP IP address: ");
  Serial.println(WiFi.softAPIP());

  httpd_ssl_config_t config = HTTPD_SSL_CONFIG_DEFAULT();
  config.servercert = (const uint8_t *)server_cert;
  config.servercert_len = sizeof(server_cert);
  config.prvtkey_pem = (const uint8_t *)server_key;
  config.prvtkey_len = sizeof(server_key);
  config.port_secure = 443;

  esp_err_t err = httpd_ssl_start(&https_server, &config);
  if (err != ESP_OK) {
    Serial.printf("HTTPS server start failed: 0x%x\n", err);
    return;
  }

  httpd_uri_t root_uri = {};
  root_uri.uri = "/";
  root_uri.method = HTTP_GET;
  root_uri.handler = handle_root;
  root_uri.user_ctx = NULL;

  err = httpd_register_uri_handler(https_server, &root_uri);
  if (err != ESP_OK) {
    Serial.printf("Route registration failed: 0x%x\n", err);
    return;
  }

  Serial.println("HTTPS server started on port 443");
  Serial.println("Open https://192.168.4.1/");
}

void loop() {
  delay(1000);
}
