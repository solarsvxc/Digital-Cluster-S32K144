import React from 'react';

interface IconProps {
  size?: number;
  className?: string;
}

export const TurnLeftIcon: React.FC<IconProps> = ({ size = 28, className }) => (
  <svg width={size} height={size} viewBox="0 0 28 24" fill="none" className={className} aria-hidden="true">
    <path
      d="M12.5 3L3 12L12.5 21V15.5H25V8.5H12.5V3Z"
      fill="currentColor"
    />
  </svg>
);

export const TurnRightIcon: React.FC<IconProps> = ({ size = 28, className }) => (
  <svg width={size} height={size} viewBox="0 0 28 24" fill="none" className={className} aria-hidden="true">
    <path
      d="M15.5 3L25 12L15.5 21V15.5H3V8.5H15.5V3Z"
      fill="currentColor"
    />
  </svg>
);

export const HazardIcon: React.FC<IconProps> = ({ size = 22, className }) => (
  <svg width={size} height={size} viewBox="0 0 24 24" fill="none" className={className} aria-hidden="true">
    <path
      d="M12 3.2L21.5 19.8H2.5L12 3.2Z"
      stroke="currentColor"
      strokeWidth="1.9"
      strokeLinejoin="round"
    />
    <path
      d="M12 8.2L16.6 16.5H7.4L12 8.2Z"
      stroke="currentColor"
      strokeWidth="1.4"
      strokeLinejoin="round"
    />
  </svg>
);

export const SeatbeltIcon: React.FC<IconProps> = ({ size = 22, className }) => (
  <svg width={size} height={size} viewBox="0 0 24 24" fill="none" className={className} aria-hidden="true">
    <circle cx="12" cy="5.5" r="2.3" fill="currentColor" />
    <path
      d="M8 10.5C8 9.4 8.9 8.5 10 8.5H14C15.1 8.5 16 9.4 16 10.5V15H17.5V20H15.5V17H8.5V20H6.5V15H8V10.5Z"
      stroke="currentColor"
      strokeWidth="1.6"
      strokeLinejoin="round"
    />
    <path d="M7.5 9.2L16.2 17" stroke="currentColor" strokeWidth="2.1" strokeLinecap="round" />
  </svg>
);

export const DoorOpenIcon: React.FC<IconProps> = ({ size = 22, className }) => (
  <svg width={size} height={size} viewBox="0 0 24 24" fill="none" className={className} aria-hidden="true">
    <rect x="8.5" y="4" width="7" height="16" rx="2.5" stroke="currentColor" strokeWidth="1.7" />
    <path d="M8.5 9L4 6.5" stroke="currentColor" strokeWidth="1.9" strokeLinecap="round" />
    <path d="M15.5 9L20 6.5" stroke="currentColor" strokeWidth="1.9" strokeLinecap="round" />
    <path d="M9.5 14.5H14.5" stroke="currentColor" strokeWidth="1.4" strokeLinecap="round" />
  </svg>
);

export const FuelIcon: React.FC<IconProps> = ({ size = 20, className }) => (
  <svg width={size} height={size} viewBox="0 0 24 24" fill="none" className={className} aria-hidden="true">
    <path
      d="M5 19V5.5C5 4.7 5.7 4 6.5 4H13.5C14.3 4 15 4.7 15 5.5V19M4 19H16"
      stroke="currentColor"
      strokeWidth="1.8"
      strokeLinecap="round"
      strokeLinejoin="round"
    />
    <rect x="7.5" y="6.8" width="5" height="3.8" rx="0.6" stroke="currentColor" strokeWidth="1.5" />
    <path
      d="M15 9H17.2C18 9 18.6 9.6 18.6 10.4V15.4C18.6 16.2 19.2 16.8 20 16.8C20.8 16.8 21.4 16.2 21.4 15.4V9.2L19 6.5"
      stroke="currentColor"
      strokeWidth="1.7"
      strokeLinecap="round"
      strokeLinejoin="round"
    />
  </svg>
);

export const CoolantTempIcon: React.FC<IconProps> = ({ size = 21, className }) => (
  <svg width={size} height={size} viewBox="0 0 24 24" fill="none" className={className} aria-hidden="true">
    <path d="M12 4V14" stroke="currentColor" strokeWidth="2.1" strokeLinecap="round" />
    <circle cx="12" cy="15.5" r="2.2" fill="currentColor" />
    <path d="M12 6.5H15.5M12 9.5H15.5M12 12.5H15.5" stroke="currentColor" strokeWidth="1.5" strokeLinecap="round" />
    <path
      d="M4.5 18.5C6 17.4 7.5 17.4 9 18.5C10.5 19.6 13.5 19.6 15 18.5C16.5 17.4 18 17.4 19.5 18.5"
      stroke="currentColor"
      strokeWidth="1.7"
      strokeLinecap="round"
    />
  </svg>
);

export const BatteryIcon: React.FC<IconProps> = ({ size = 21, className }) => (
  <svg width={size} height={size} viewBox="0 0 24 24" fill="none" className={className} aria-hidden="true">
    <rect x="3.5" y="7" width="17" height="11.5" rx="1.5" stroke="currentColor" strokeWidth="1.8" />
    <path d="M7 7V5H9.5V7M14.5 7V5H17V7" stroke="currentColor" strokeWidth="1.7" strokeLinejoin="round" />
    <path d="M6.8 12.8H10.2M14.2 12.8H17.6M15.9 11.1V14.5" stroke="currentColor" strokeWidth="1.6" strokeLinecap="round" />
  </svg>
);

export const ParkingBrakeIcon: React.FC<IconProps> = ({ size = 22, className }) => (
  <svg width={size} height={size} viewBox="0 0 24 24" fill="none" className={className} aria-hidden="true">
    <circle cx="12" cy="12" r="6.8" stroke="currentColor" strokeWidth="1.8" />
    <path
      d="M4.2 7.5C2.8 9.8 2.8 14.2 4.2 16.5M19.8 7.5C21.2 9.8 21.2 14.2 19.8 16.5"
      stroke="currentColor"
      strokeWidth="1.8"
      strokeLinecap="round"
    />
    <path
      d="M10.2 15.2V8.8H12.8C13.9 8.8 14.6 9.5 14.6 10.6C14.6 11.7 13.9 12.4 12.8 12.4H10.2"
      stroke="currentColor"
      strokeWidth="1.8"
      strokeLinecap="round"
      strokeLinejoin="round"
    />
  </svg>
);

export const TpmsIcon: React.FC<IconProps> = ({ size = 22, className }) => (
  <svg width={size} height={size} viewBox="0 0 24 24" fill="none" className={className} aria-hidden="true">
    <path
      d="M6.5 6.5C4.5 9.2 4.5 14 6.8 17H17.2C19.5 14 19.5 9.2 17.5 6.5"
      stroke="currentColor"
      strokeWidth="1.8"
      strokeLinecap="round"
      strokeLinejoin="round"
    />
    <path d="M8.2 17V19M12 17V19M15.8 17V19" stroke="currentColor" strokeWidth="1.6" strokeLinecap="round" />
    <path d="M12 8.2V12.2" stroke="currentColor" strokeWidth="2" strokeLinecap="round" />
    <circle cx="12" cy="14.6" r="1.1" fill="currentColor" />
  </svg>
);

export const AlertTriangleIcon: React.FC<IconProps> = ({ size = 20, className }) => (
  <svg width={size} height={size} viewBox="0 0 24 24" fill="none" className={className} aria-hidden="true">
    <path
      d="M12 3.5L21 19.5H3L12 3.5Z"
      stroke="currentColor"
      strokeWidth="1.9"
      strokeLinejoin="round"
    />
    <path d="M12 9.5V13.8" stroke="currentColor" strokeWidth="2" strokeLinecap="round" />
    <circle cx="12" cy="16.8" r="1" fill="currentColor" />
  </svg>
);
