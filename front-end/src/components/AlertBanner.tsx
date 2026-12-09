import React from 'react';
import type { AlertItem } from '../types/telemetry';
import { AlertTriangleIcon } from './AutomotiveIcons';

interface AlertBannerProps {
  visibleAlerts: AlertItem[];
  acknowledgedCount: number;
  activeAlertIndex: number;
  onAcknowledgeAlert: (id: string) => void;
  onCycleAlert: () => void;
  onRestoreAcknowledged: () => void;
}

export const AlertBanner: React.FC<AlertBannerProps> = ({
  visibleAlerts,
  acknowledgedCount,
  activeAlertIndex,
  onAcknowledgeAlert,
  onCycleAlert,
  onRestoreAcknowledged,
}) => {
  const currentAlert =
    visibleAlerts.length > 0
      ? visibleAlerts[activeAlertIndex % visibleAlerts.length]
      : null;

  return (
    <div
      className={`alert-banner ${currentAlert ? currentAlert.severity : 'calm'}`}
      role="region"
      aria-live="polite"
      aria-label="Khu vực cảnh báo ưu tiên"
    >
      {currentAlert ? (
        <div className="alert-banner-active">
          <div className="alert-banner-main">
            <span className="alert-priority-pill tabular">
              {currentAlert.severity === 'critical'
                ? 'P1 Khẩn cấp'
                : currentAlert.severity === 'warning'
                  ? 'P2 Cảnh báo'
                  : 'P3 Thông tin'}
            </span>
            <span className="alert-title-group">
              <AlertTriangleIcon size={17} />
              <span>{currentAlert.title}</span>
            </span>
            <span className="alert-banner-detail">{currentAlert.detail}</span>
          </div>

          <div className="alert-btn-row">
            {visibleAlerts.length > 1 && (
              <button
                type="button"
                className="alert-action-btn"
                onClick={onCycleAlert}
              >
                Xem tiếp ({(activeAlertIndex % visibleAlerts.length) + 1}/{visibleAlerts.length})
              </button>
            )}
            {currentAlert.dismissible ? (
              <button
                type="button"
                className="alert-action-btn"
                onClick={() => onAcknowledgeAlert(currentAlert.id)}
              >
                Xác nhận
              </button>
            ) : (
              <span className="alert-lock-note">Khóa đến khi xử lý xong</span>
            )}
          </div>
        </div>
      ) : (
        <div className="alert-calm">
          <span className="calm-status">
            <span className="hmi-status-dot connected" />
            Hệ thống vận hành bình thường
          </span>
          {acknowledgedCount > 0 ? (
            <button
              type="button"
              className="alert-action-btn"
              onClick={onRestoreAcknowledged}
            >
              Hiện lại {acknowledgedCount} cảnh báo đã ẩn
            </button>
          ) : (
            <span className="tabular" style={{ fontSize: '0.78rem' }}>
              0 lỗi hoạt động
            </span>
          )}
        </div>
      )}
    </div>
  );
};
