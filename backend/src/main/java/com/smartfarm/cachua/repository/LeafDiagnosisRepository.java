package com.smartfarm.cachua.repository;

import com.smartfarm.cachua.model.LeafDiagnosis;
import org.springframework.data.jpa.repository.JpaRepository;

import java.util.Optional;

public interface LeafDiagnosisRepository extends JpaRepository<LeafDiagnosis, Long> {
    Optional<LeafDiagnosis> findTopByOrderByCapturedAtDesc();
}
