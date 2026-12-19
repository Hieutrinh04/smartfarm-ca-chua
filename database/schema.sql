-- ============================================================
-- SmartFarm Cà Chua - MySQL 8.0 Database Schema & Seed Data
-- ============================================================
CREATE DATABASE IF NOT EXISTS smartfarm_cachua
  CHARACTER SET utf8mb4
  COLLATE utf8mb4_unicode_ci;

USE smartfarm_cachua;

-- 1. Trạng thái thiết bị ESP32 & nhà kính
CREATE TABLE IF NOT EXISTS device_status (
  id BIGINT PRIMARY KEY AUTO_INCREMENT,
  greenhouse_name VARCHAR(120) NOT NULL DEFAULT 'Nhà kính số 1',
  hostname VARCHAR(120) NOT NULL DEFAULT 'smartfarm-cachua.local',
  ip_address VARCHAR(45) NOT NULL DEFAULT '192.168.1.50',
  wifi_rssi INT NOT NULL DEFAULT -58,
  uptime_seconds BIGINT NOT NULL DEFAULT 277200,
  firmware_version VARCHAR(32) NOT NULL DEFAULT 'v2.1',
  online BOOLEAN NOT NULL DEFAULT TRUE,
  control_mode VARCHAR(16) NOT NULL DEFAULT 'AUTO', -- AUTO | MANUAL
  push_notifications_enabled BOOLEAN NOT NULL DEFAULT TRUE,
  last_seen_at DATETIME(6) NOT NULL DEFAULT CURRENT_TIMESTAMP(6),
  latest_message VARCHAR(255) DEFAULT 'Tự động tắt hệ thống làm khô đất.',
  latest_message_at DATETIME(6) NOT NULL DEFAULT CURRENT_TIMESTAMP(6)
);

-- 2. Ngưỡng điều khiển tự động (6 ngưỡng theo giao diện Cài đặt)
CREATE TABLE IF NOT EXISTS threshold_config (
  id BIGINT PRIMARY KEY AUTO_INCREMENT,
  temp_high DOUBLE NOT NULL DEFAULT 30.0,        -- 22 - 40 °C
  temp_low DOUBLE NOT NULL DEFAULT 18.0,         -- 5 - 25 °C
  soil_dry DOUBLE NOT NULL DEFAULT 55.0,         -- 30 - 80 %
  soil_wet DOUBLE NOT NULL DEFAULT 72.0,         -- 60 - 100 %
  air_humidity_low DOUBLE NOT NULL DEFAULT 65.0, -- 0 - 80 %
  air_humidity_high DOUBLE NOT NULL DEFAULT 75.0,-- 20 - 98 %
  updated_at DATETIME(6) NOT NULL DEFAULT CURRENT_TIMESTAMP(6) ON UPDATE CURRENT_TIMESTAMP(6)
);

-- 3. Trạng thái 4 hệ thống & 4 thiết bị chấp hành
CREATE TABLE IF NOT EXISTS actuator_state (
  id BIGINT PRIMARY KEY AUTO_INCREMENT,
  -- 4 hệ thống logic
  heating_on BOOLEAN NOT NULL DEFAULT FALSE,      -- Làm ấm (Đèn sưởi)
  cooling_on BOOLEAN NOT NULL DEFAULT FALSE,      -- Làm mát (Quạt + Phun sương)
  watering_on BOOLEAN NOT NULL DEFAULT FALSE,     -- Tưới (Bơm nước)
  soil_drying_on BOOLEAN NOT NULL DEFAULT FALSE,  -- Làm khô đất (Quạt thông gió)
  -- 4 thiết bị vật lý (tổng hợp từ 4 hệ thống)
  lamp_on BOOLEAN NOT NULL DEFAULT FALSE,
  fan_on BOOLEAN NOT NULL DEFAULT FALSE,
  pump_on BOOLEAN NOT NULL DEFAULT FALSE,
  mist_on BOOLEAN NOT NULL DEFAULT FALSE,
  updated_at DATETIME(6) NOT NULL DEFAULT CURRENT_TIMESTAMP(6) ON UPDATE CURRENT_TIMESTAMP(6)
);

-- 4. Lịch sử dữ liệu cảm biến (Nhiệt độ, Độ ẩm không khí, Độ ẩm đất)
CREATE TABLE IF NOT EXISTS sensor_readings (
  id BIGINT PRIMARY KEY AUTO_INCREMENT,
  temperature DOUBLE NOT NULL,
  air_humidity DOUBLE NOT NULL,
  soil_moisture DOUBLE NOT NULL,
  recorded_at DATETIME(6) NOT NULL DEFAULT CURRENT_TIMESTAMP(6),
  INDEX idx_sensor_recorded_at (recorded_at DESC)
);

-- 5. Nhật ký cảnh báo (Vượt ngưỡng, Thao tác sai, Bệnh lá)
CREATE TABLE IF NOT EXISTS alert_events (
  id BIGINT PRIMARY KEY AUTO_INCREMENT,
  category VARCHAR(32) NOT NULL, -- THRESHOLD | WRONG_ACTION | LEAF_DISEASE
  severity VARCHAR(16) NOT NULL DEFAULT 'WARNING', -- INFO | WARNING | CRITICAL
  title VARCHAR(160) NOT NULL,
  description VARCHAR(500) NOT NULL,
  is_read BOOLEAN NOT NULL DEFAULT FALSE,
  created_at DATETIME(6) NOT NULL DEFAULT CURRENT_TIMESTAMP(6),
  INDEX idx_alerts_created_at (created_at DESC),
  INDEX idx_alerts_category (category)
);

-- 6. Kết quả AI kiểm tra bệnh lá cà chua
CREATE TABLE IF NOT EXISTS leaf_diagnoses (
  id BIGINT PRIMARY KEY AUTO_INCREMENT,
  disease_name VARCHAR(120) NOT NULL,
  confidence INT NOT NULL, -- 0 - 100 (%)
  bed_location VARCHAR(64) NOT NULL DEFAULT 'Luống 3',
  recommendation VARCHAR(500) NOT NULL,
  healthy BOOLEAN NOT NULL DEFAULT FALSE,
  captured_at DATETIME(6) NOT NULL DEFAULT CURRENT_TIMESTAMP(6),
  INDEX idx_leaf_captured_at (captured_at DESC)
);
