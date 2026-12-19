package com.smartfarm.cachua.service;

import org.springframework.beans.factory.annotation.Value;
import org.springframework.stereotype.Component;

import java.net.URI;
import java.net.http.HttpClient;
import java.net.http.HttpRequest;
import java.net.http.HttpResponse;
import java.time.Duration;
import java.util.Optional;

@Component
public class Esp32BridgeClient {

    private final HttpClient httpClient = HttpClient.newBuilder()
            .connectTimeout(Duration.ofSeconds(3))
            .build();

    @Value("${smartfarm.esp32.base-url:http://smartfarm-cachua.local}")
    private volatile String baseUrl;

    @Value("${smartfarm.esp32.enabled:true}")
    private volatile boolean enabled;

    public String getBaseUrl() {
        return baseUrl;
    }

    public void setBaseUrl(String url) {
        if (url != null && !url.isBlank()) {
            String trimmed = url.trim();
            if (!trimmed.startsWith("http://") && !trimmed.startsWith("https://")) {
                trimmed = "http://" + trimmed;
            }
            if (trimmed.endsWith("/")) {
                trimmed = trimmed.substring(0, trimmed.length() - 1);
            }
            this.baseUrl = trimmed;
        }
    }

    public boolean isEnabled() {
        return enabled;
    }

    public Optional<String> fetchStatusJson() {
        if (!enabled || baseUrl == null || baseUrl.isBlank()) return Optional.empty();
        return get(baseUrl + "/status");
    }

    public Optional<String> sendMode(boolean auto) {
        if (!enabled || baseUrl == null || baseUrl.isBlank()) return Optional.empty();
        return get(baseUrl + "/mode?auto=" + (auto ? 1 : 0));
    }

    public Optional<String> sendSystemCommand(int sysIndex, boolean on, boolean confirmed) {
        if (!enabled || baseUrl == null || baseUrl.isBlank()) return Optional.empty();
        String url = baseUrl + "/cmd?sys=" + sysIndex + "&on=" + (on ? 1 : 0) + "&confirm=" + (confirmed ? 1 : 0);
        return get(url);
    }

    public Optional<String> sendThresholds(double tLow, double tHigh, double sLow, double sHigh, double hLow, double hHigh) {
        if (!enabled || baseUrl == null || baseUrl.isBlank()) return Optional.empty();
        String url = String.format(java.util.Locale.ROOT,
                "%s/thresholds?tl=%.1f&th=%.1f&sl=%d&sh=%d&hl=%d&hh=%d",
                baseUrl, tLow, tHigh, Math.round(sLow), Math.round(sHigh), Math.round(hLow), Math.round(hHigh));
        return get(url);
    }

    public Optional<String> sendAllOff() {
        if (!enabled || baseUrl == null || baseUrl.isBlank()) return Optional.empty();
        return get(baseUrl + "/cmd?alloff=1");
    }

    private Optional<String> get(String url) {
        try {
            HttpRequest req = HttpRequest.newBuilder()
                    .uri(URI.create(url))
                    .timeout(Duration.ofSeconds(4))
                    .GET()
                    .build();
            HttpResponse<String> res = httpClient.send(req, HttpResponse.BodyHandlers.ofString());
            if (res.statusCode() >= 200 && res.statusCode() < 300) {
                return Optional.ofNullable(res.body());
            }
        } catch (Exception ignored) {
            // ESP32 offline or unreachable on LAN
        }
        return Optional.empty();
    }
}
