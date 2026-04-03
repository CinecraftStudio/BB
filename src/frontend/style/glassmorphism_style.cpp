// src/frontend/style/glassmorphism_style.cpp
#include "glassmorphism_style.h"
namespace BB {
QString GlassmorphismStyle::cardStyle() {
    return "background:rgba(255,255,255,0.05);border:1px solid rgba(255,255,255,0.12);"
           "border-radius:12px;backdrop-filter:blur(20px);padding:14px;";
}
QString GlassmorphismStyle::buttonPrimary() {
    return "background:#e11d48;color:white;border-radius:5px;padding:6px 14px;"
           "font-weight:700;font-size:11px;border:none;";
}
QString GlassmorphismStyle::buttonOutline() {
    return "background:#27272a;color:#fafafa;border:1px solid #3f3f46;"
           "border-radius:5px;padding:6px 14px;font-weight:600;font-size:11px;";
}
QString GlassmorphismStyle::buttonGreen() {
    return "background:#16a34a;color:white;border-radius:5px;padding:6px 14px;"
           "font-weight:700;font-size:11px;border:none;";
}
QString GlassmorphismStyle::inputStyle() {
    return "background:rgba(255,255,255,0.06);border:1px solid #3f3f46;"
           "border-radius:4px;color:#fafafa;padding:4px 7px;";
}
QString GlassmorphismStyle::warnBoxStyle() {
    return "background:rgba(239,68,68,0.08);border:1px solid rgba(239,68,68,0.25);"
           "border-radius:6px;padding:10px 12px;";
}
} // namespace BB
