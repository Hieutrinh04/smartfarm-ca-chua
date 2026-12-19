-- ============================================================
-- SmartFarm Cà Chua - PostgreSQL Schema
-- Tạo database trước trong pgAdmin hoặc psql:
--   CREATE DATABASE smartfarm_cachua;
-- ============================================================

-- 1. Trạng thái thiết bị ESP32 & nhà kính
CREATE TABLE IF NOT EXISTS device_status (
  id BIGSERIAL PRIMARY KEY,
  greenhouse_name VARCHAR(120) NOT NULL DEFAULT 'Nhà kính số 1',
  hostname VARCHAR(120) NOT NULL DEFAULT 'smartfarm-cachua.local',
  ip_address VARCHAR(45) NOT NULL DEFAULT '192.168.1.50',
  wifi_rssi INTEGER NOT NULL DEFAULT -58,
  uptime_seconds BIGINT NOT NULL DEFAULT 277200,
  firmware_version VARCHAR(32) NOT NULL DEFAULT 'v2.1',
  online BOOLEAN NOT NULL DEFAULT TRUE,
  control_mode VARCHAR(16) NOT NULL DEFAULT 'AUTO',
  push_notifications_enabled BOOLEAN NOT NULL DEFAULT TRUE,
  last_seen_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
  latest_message VARCHAR(255) DEFAULT 'Tự động tắt hệ thống làm khô đất.',
  latest_message_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP
);

-- 2. Ngưỡng điều khiển tự động (6 ngưỡng theo giao diện Cài đặt)
CREATE TABLE IF NOT EXISTS threshold_config (
  id BIGSERIAL PRIMARY KEY,
  temp_high DOUBLE PRECISION NOT NULL DEFAULT 30.0,
  temp_low DOUBLE PRECISION NOT NULL DEFAULT 18.0,
  soil_dry DOUBLE PRECISION NOT NULL DEFAULT 55.0,
  soil_wet DOUBLE PRECISION NOT NULL DEFAULT 72.0,
  air_humidity_low DOUBLE PRECISION NOT NULL DEFAULT 65.0,
  air_humidity_high DOUBLE PRECISION NOT NULL DEFAULT 75.0,
  updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP
);

-- 3. Trạng thái 4 hệ thống & 4 thiết bị chấp hành
CREATE TABLE IF NOT EXISTS actuator_state (
  id BIGSERIAL PRIMARY KEY,
  heating_on BOOLEAN NOT NULL DEFAULT FALSE,
  cooling_on BOOLEAN NOT NULL DEFAULT FALSE,
  watering_on BOOLEAN NOT NULL DEFAULT FALSE,
  soil_drying_on BOOLEAN NOT NULL DEFAULT FALSE,
  lamp_on BOOLEAN NOT NULL DEFAULT FALSE,
  fan_on BOOLEAN NOT NULL DEFAULT FALSE,
  pump_on BOOLEAN NOT NULL DEFAULT FALSE,
  mist_on BOOLEAN NOT NULL DEFAULT FALSE,
  window_open BOOLEAN NOT NULL DEFAULT FALSE,
  updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP
);

-- 4. Lịch sử dữ liệu cảm biến
CREATE TABLE IF NOT EXISTS sensor_readings (
  id BIGSERIAL PRIMARY KEY,
  temperature DOUBLE PRECISION NOT NULL,
  air_humidity DOUBLE PRECISION NOT NULL,
  soil_moisture DOUBLE PRECISION NOT NULL,
  recorded_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP
);
CREATE INDEX IF NOT EXISTS idx_sensor_recorded_at ON sensor_readings (recorded_at DESC);

-- 5. Nhật ký cảnh báo (Vượt ngưỡng, Thao tác sai, Bệnh lá)
CREATE TABLE IF NOT EXISTS alert_events (
  id BIGSERIAL PRIMARY KEY,
  category VARCHAR(32) NOT NULL,
  severity VARCHAR(16) NOT NULL DEFAULT 'WARNING',
  title VARCHAR(160) NOT NULL,
  description VARCHAR(500) NOT NULL,
  is_read BOOLEAN NOT NULL DEFAULT FALSE,
  created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP
);
CREATE INDEX IF NOT EXISTS idx_alerts_created_at ON alert_events (created_at DESC);
CREATE INDEX IF NOT EXISTS idx_alerts_category ON alert_events (category);

-- 6. Kết quả AI kiểm tra bệnh lá cà chua
CREATE TABLE IF NOT EXISTS leaf_diagnoses (
  id BIGSERIAL PRIMARY KEY,
  disease_name VARCHAR(120) NOT NULL,
  confidence INTEGER NOT NULL,
  bed_location VARCHAR(64) NOT NULL DEFAULT 'Luống 3',
  recommendation VARCHAR(500) NOT NULL,
  healthy BOOLEAN NOT NULL DEFAULT FALSE,
  captured_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP
);
CREATE INDEX IF NOT EXISTS idx_leaf_captured_at ON leaf_diagnoses (captured_at DESC);
