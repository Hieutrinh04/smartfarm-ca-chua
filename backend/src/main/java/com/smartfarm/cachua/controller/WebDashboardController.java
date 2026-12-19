package com.smartfarm.cachua.controller;

import com.smartfarm.cachua.service.SmartFarmService;
import org.springframework.stereotype.Controller;
import org.springframework.ui.Model;
import org.springframework.web.bind.annotation.GetMapping;

@Controller
public class WebDashboardController {

    private final SmartFarmService service;

    public WebDashboardController(SmartFarmService service) {
        this.service = service;
    }

    @GetMapping({"/", "/tong-quan", "/dieu-khien", "/bieu-do", "/canh-bao", "/raspberry", "/cai-dat"})
    public String dashboard(Model model) {
        var snapshot = service.getSnapshot();
        model.addAttribute("device", snapshot.device());
        model.addAttribute("thresholds", snapshot.thresholds());
        model.addAttribute("actuators", snapshot.actuators());
        model.addAttribute("reading", snapshot.latestReading());
        model.addAttribute("leaf", snapshot.latestLeafDiagnosis());
        model.addAttribute("unreadAlerts", snapshot.unreadAlerts());
        model.addAttribute("alerts", snapshot.alerts());
        model.addAttribute("simulatorEnabled", snapshot.simulatorEnabled());
        model.addAttribute("esp32HardwareConnected", snapshot.esp32HardwareConnected());
        model.addAttribute("raspberryPi", snapshot.raspberryPi());
        model.addAttribute("raspberryPiConnected", snapshot.raspberryPiConnected());
        return "index";
    }
}
