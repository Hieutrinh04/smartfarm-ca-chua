package com.smartfarm.cachua.model;

import jakarta.persistence.*;
import java.time.LocalDateTime;

@Entity
@Table(name = "leaf_diagnoses", indexes = {
        @Index(name = "idx_leaf_captured_at", columnList = "captured_at")
})
public class LeafDiagnosis {

    @Id
    @GeneratedValue(strategy = GenerationType.IDENTITY)
    private Long id;

    @Column(name = "disease_name", nullable = false, length = 120)
    private String diseaseName;

    @Column(nullable = false)
    private int confidence;

    @Column(name = "bed_location", nullable = false, length = 64)
    private String bedLocation = "Luống 3";

    @Column(nullable = false, length = 500)
    private String recommendation;

    @Column(nullable = false)
    private boolean healthy = false;

    @Column(name = "captured_at", nullable = false)
    private LocalDateTime capturedAt = LocalDateTime.now();

    public LeafDiagnosis() {}

    public LeafDiagnosis(String diseaseName, int confidence, String bedLocation, String recommendation, boolean healthy, LocalDateTime capturedAt) {
        this.diseaseName = diseaseName;
        this.confidence = confidence;
        this.bedLocation = bedLocation;
        this.recommendation = recommendation;
        this.healthy = healthy;
        this.capturedAt = capturedAt;
    }

    public Long getId() { return id; }
    public void setId(Long id) { this.id = id; }

    public String getDiseaseName() { return diseaseName; }
    public void setDiseaseName(String diseaseName) { this.diseaseName = diseaseName; }

    public int getConfidence() { return confidence; }
    public void setConfidence(int confidence) { this.confidence = confidence; }

    public String getBedLocation() { return bedLocation; }
    public void setBedLocation(String bedLocation) { this.bedLocation = bedLocation; }

    public String getRecommendation() { return recommendation; }
    public void setRecommendation(String recommendation) { this.recommendation = recommendation; }

    public boolean isHealthy() { return healthy; }
    public void setHealthy(boolean healthy) { this.healthy = healthy; }

    public LocalDateTime getCapturedAt() { return capturedAt; }
    public void setCapturedAt(LocalDateTime capturedAt) { this.capturedAt = capturedAt; }
}
