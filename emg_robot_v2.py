import sys
import numpy as np
from PyQt5.QtWidgets import (
    QApplication, QMainWindow, QWidget, QHBoxLayout, QVBoxLayout,
    QLabel, QFrame, QSizePolicy
)
from PyQt5.QtCore import Qt, QTimer, QRectF, QPointF, pyqtSignal, QPropertyAnimation, QEasingCurve, pyqtProperty
from PyQt5.QtGui import (
    QPainter, QColor, QPen, QBrush, QFont, QLinearGradient,
    QPainterPath, QRadialGradient
)
import math
import random

COLORS = {
    'bg_dark':       QColor(10, 14, 26),
    'bg_panel':      QColor(16, 22, 40),
    'bg_card':       QColor(22, 30, 54),
    'accent_blue':   QColor(26, 143, 255),
    'accent_green':  QColor(34, 200, 138),
    'accent_yellow': QColor(240, 165, 0),
    'accent_red':    QColor(255, 60, 80),
    'text_primary':  QColor(220, 230, 255),
    'text_secondary':QColor(100, 120, 180),
    'border':        QColor(40, 60, 100),
}


class NeuralNetwork:
    def __init__(self):
        self.W1 = np.array([
            [ 0.8, -0.3],
            [-0.4,  0.9],
            [ 0.6,  0.7],
            [-0.5,  0.5]
        ])
        self.b1 = np.array([0.1, -0.1, 0.2, 0.0])
        self.W2 = np.array([
            [ 0.7, -0.6,  0.8, -0.4],
            [-0.5,  0.8, -0.3,  0.7]
        ])
        self.b2 = np.array([0.0, 0.0])
        self.input_activations  = np.zeros(2)
        self.hidden_activations = np.zeros(4)
        self.output_activations = np.zeros(2)

    def forward(self, emg_left, emg_right):
        x = np.array([emg_left, emg_right])
        self.input_activations = x
        z1 = np.dot(self.W1, x) + self.b1
        self.hidden_activations = np.tanh(z1)
        z2 = np.dot(self.W2, self.hidden_activations) + self.b2
        self.output_activations = 1 / (1 + np.exp(-z2))
        return self.output_activations

    def get_all_activations(self):
        return {
            'input':  self.input_activations,
            'hidden': self.hidden_activations,
            'output': self.output_activations
        }


class LeverSwitch(QWidget):
    toggled = pyqtSignal(bool)

    def __init__(self, color, parent=None):
        super().__init__(parent)
        self.color = color
        self.setFixedSize(56, 28)
        self.setCursor(Qt.PointingHandCursor)
        self._on = False
        self._knob_x = 4.0

        self._anim = QPropertyAnimation(self, b"knob_x", self)
        self._anim.setDuration(220)
        self._anim.setEasingCurve(QEasingCurve.OutBack)

    def get_knob_x(self):
        return self._knob_x

    def set_knob_x(self, val):
        self._knob_x = val
        self.update()

    knob_x = pyqtProperty(float, get_knob_x, set_knob_x)

    @property
    def is_on(self):
        return self._on

    def set_on(self, value):
        if self._on == value:
            return
        self._on = value
        target = self.width() - 26.0 if value else 4.0
        self._anim.stop()
        self._anim.setStartValue(self._knob_x)
        self._anim.setEndValue(target)
        self._anim.start()
        self.update()

    def mousePressEvent(self, event):
        self.set_on(not self._on)
        self.toggled.emit(self._on)

    def paintEvent(self, event):
        painter = QPainter(self)
        painter.setRenderHint(QPainter.Antialiasing)
        w, h = self.width(), self.height()
        track_h = 12
        ty = (h - track_h) / 2

        track_path = QPainterPath()
        track_path.addRoundedRect(0, ty, w, track_h, track_h / 2, track_h / 2)

        if self._on:
            fill = QColor(self.color.red(), self.color.green(), self.color.blue(), 60)
            border = QColor(self.color.red(), self.color.green(), self.color.blue(), 140)
        else:
            fill = QColor(30, 40, 65)
            border = QColor(50, 70, 110)

        painter.fillPath(track_path, fill)
        painter.setPen(QPen(border, 1))
        painter.drawPath(track_path)

        kx = self._knob_x
        ky = h / 2
        kr = 10

        shadow_brush = QBrush(QColor(0, 0, 0, 60))
        painter.setPen(Qt.NoPen)
        painter.setBrush(shadow_brush)
        painter.drawEllipse(QPointF(kx + kr + 2, ky + 2), kr, kr)

        if self._on:
            knob_fill = QColor(
                min(255, self.color.red() + 20),
                min(255, self.color.green() + 20),
                min(255, self.color.blue() + 20)
            )
            knob_border = self.color
        else:
            knob_fill = QColor(55, 70, 100)
            knob_border = QColor(80, 100, 140)

        painter.setBrush(QBrush(knob_fill))
        painter.setPen(QPen(knob_border, 1.5))
        painter.drawEllipse(QPointF(kx + kr, ky), kr, kr)

        dot_color = self.color if self._on else QColor(100, 120, 160)
        painter.setBrush(QBrush(dot_color))
        painter.setPen(Qt.NoPen)
        painter.drawEllipse(QPointF(kx + kr, ky), 4, 4)


class EMGSignalWidget(QWidget):
    def __init__(self, color, parent=None):
        super().__init__(parent)
        self.color = color
        self.setFixedHeight(52)
        self.signal_data = [0.0] * 60
        self.active = False

    def set_active(self, active):
        self.active = active

    def update_signal(self):
        if self.active:
            base = 0.72
            noise = random.gauss(0, 0.14)
            spike = abs(random.gauss(0, 0.15))
            new_sample = min(1.0, max(0.0, base + noise + spike))
        else:
            new_sample = abs(random.gauss(0, 0.018))
        self.signal_data.pop(0)
        self.signal_data.append(new_sample)
        self.update()

    def get_current_level(self):
        return max(self.signal_data[-5:])

    def paintEvent(self, event):
        painter = QPainter(self)
        painter.setRenderHint(QPainter.Antialiasing)
        w, h = self.width(), self.height()

        painter.fillRect(0, 0, w, h, QColor(8, 13, 26))

        pen = QPen(QColor(20, 40, 70), 0.5, Qt.DotLine)
        painter.setPen(pen)
        for i in range(1, 4):
            y = int(h * i / 4)
            painter.drawLine(0, y, w, y)

        if len(self.signal_data) < 2:
            return

        path = QPainterPath()
        step = w / (len(self.signal_data) - 1)
        for i, val in enumerate(self.signal_data):
            x = i * step
            y = h / 2 - val * (h * 0.44)
            if i == 0:
                path.moveTo(x, y)
            else:
                path.lineTo(x, y)

        alpha = 210 if self.active else 100
        pen = QPen(QColor(self.color.red(), self.color.green(), self.color.blue(), alpha), 1.6)
        painter.setPen(pen)
        painter.drawPath(path)

        if self.active:
            glow_pen = QPen(QColor(self.color.red(), self.color.green(), self.color.blue(), 35), 6)
            painter.setPen(glow_pen)
            painter.drawPath(path)


class EMGChannelBlock(QWidget):
    lever_toggled = pyqtSignal(bool)

    def __init__(self, label, color, parent=None):
        super().__init__(parent)
        self.color = color
        self._build(label, color)

    def _build(self, label, color):
        layout = QVBoxLayout(self)
        layout.setContentsMargins(10, 10, 10, 10)
        layout.setSpacing(6)

        lbl = QLabel(label)
        lbl.setStyleSheet(f"color: rgb({color.red()},{color.green()},{color.blue()}); "
                          f"font-size: 10px; font-weight: bold; letter-spacing: 1px; font-family: 'Courier New';")
        layout.addWidget(lbl)

        self.signal_widget = EMGSignalWidget(color)
        layout.addWidget(self.signal_widget)

        level_row = QHBoxLayout()
        level_row.setContentsMargins(0, 0, 0, 0)
        level_row.setSpacing(6)

        self.level_bar_bg = QFrame()
        self.level_bar_bg.setFixedHeight(4)
        self.level_bar_bg.setStyleSheet("background: rgba(40,60,100,120); border-radius: 2px;")
        level_row.addWidget(self.level_bar_bg, 1)

        self.level_label = QLabel("0.00")
        self.level_label.setFixedWidth(32)
        self.level_label.setAlignment(Qt.AlignRight)
        self.level_label.setStyleSheet("color: #506090; font-size: 9px; font-family: 'Courier New';")
        level_row.addWidget(self.level_label)
        layout.addLayout(level_row)

        self.level_fill = QFrame(self.level_bar_bg)
        self.level_fill.setGeometry(0, 0, 0, 4)
        self.level_fill.setStyleSheet(f"background: rgb({color.red()},{color.green()},{color.blue()}); border-radius: 2px;")
        self.level_fill.show()

        lever_row = QHBoxLayout()
        lever_row.setContentsMargins(0, 0, 0, 0)
        lever_row.setSpacing(8)

        self.lever = LeverSwitch(color)
        self.lever.toggled.connect(self._on_lever)
        lever_row.addWidget(self.lever)

        self.state_label = QLabel("OFF")
        self.state_label.setStyleSheet("color: #405080; font-size: 10px; font-family: 'Courier New'; letter-spacing: 1px;")
        lever_row.addWidget(self.state_label)
        lever_row.addStretch()
        layout.addLayout(lever_row)

        self.setStyleSheet(f"""
            EMGChannelBlock {{
                background: rgba(22,30,54,220);
                border: 1px solid rgba(40,60,100,160);
                border-radius: 8px;
            }}
        """)

    def _on_lever(self, on):
        self.signal_widget.set_active(on)
        col = self.color
        if on:
            self.state_label.setText("ACTIVO")
            self.state_label.setStyleSheet(f"color: rgb({col.red()},{col.green()},{col.blue()}); "
                                            f"font-size: 10px; font-family: 'Courier New'; letter-spacing: 1px;")
            self.setStyleSheet(f"""
                EMGChannelBlock {{
                    background: rgba(22,30,54,220);
                    border: 1px solid rgba({col.red()},{col.green()},{col.blue()},120);
                    border-radius: 8px;
                }}
            """)
        else:
            self.state_label.setText("OFF")
            self.state_label.setStyleSheet("color: #405080; font-size: 10px; font-family: 'Courier New'; letter-spacing: 1px;")
            self.setStyleSheet("""
                EMGChannelBlock {
                    background: rgba(22,30,54,220);
                    border: 1px solid rgba(40,60,100,160);
                    border-radius: 8px;
                }
            """)
        self.lever_toggled.emit(on)

    def set_on(self, value):
        self.lever.set_on(value)
        self._on_lever(value)

    @property
    def is_on(self):
        return self.lever.is_on

    def tick(self):
        self.signal_widget.update_signal()
        level = self.signal_widget.get_current_level()
        self.level_label.setText(f"{level:.2f}")
        bar_w = int(level * self.level_bar_bg.width())
        self.level_fill.setFixedWidth(max(0, bar_w))
        return level


class EMGPanel(QWidget):
    emg_changed = pyqtSignal(float, float)

    def __init__(self, parent=None):
        super().__init__(parent)
        self.setMinimumWidth(210)
        self._build_ui()

    def _build_ui(self):
        layout = QVBoxLayout(self)
        layout.setSpacing(10)
        layout.setContentsMargins(12, 12, 12, 12)

        title = QLabel("EMG INPUT")
        title.setAlignment(Qt.AlignCenter)
        title.setStyleSheet("""
            color: #1a8fff; font-size: 11px; font-weight: bold;
            letter-spacing: 3px; padding: 5px;
            border-bottom: 1px solid #1a8fff44;
            font-family: 'Courier New';
        """)
        layout.addWidget(title)

        sub = QLabel("EMG signal ↓")
        sub.setAlignment(Qt.AlignCenter)
        sub.setStyleSheet("color: #304878; font-size: 9px; letter-spacing: 1px; font-family: 'Courier New'; font-style: italic;")
        layout.addWidget(sub)

        self.ch_left = EMGChannelBlock("BRAZO IZQUIERDO", COLORS['accent_blue'])
        self.ch_right = EMGChannelBlock("BRAZO DERECHO", COLORS['accent_green'])
        self.ch_fwd = EMGChannelBlock("AVANZAR (AMBOS)", COLORS['accent_yellow'])

        self.ch_left.lever_toggled.connect(lambda on: self._exclusive('L', on))
        self.ch_right.lever_toggled.connect(lambda on: self._exclusive('R', on))
        self.ch_fwd.lever_toggled.connect(lambda on: self._exclusive('F', on))

        layout.addWidget(self.ch_left)
        layout.addWidget(self.ch_right)
        layout.addWidget(self.ch_fwd)
        layout.addStretch()

        self.state_box = QLabel("● STANDBY")
        self.state_box.setAlignment(Qt.AlignCenter)
        self.state_box.setFixedHeight(32)
        self.state_box.setStyleSheet("""
            color: #405080; font-size: 11px; font-weight: bold;
            letter-spacing: 1px; border: 1px solid #30405060;
            border-radius: 6px; font-family: 'Courier New';
        """)
        layout.addWidget(self.state_box)

    def _exclusive(self, key, on):
        if on:
            if key != 'L': self.ch_left.set_on(False)
            if key != 'R': self.ch_right.set_on(False)
            if key != 'F': self.ch_fwd.set_on(False)

    def tick(self):
        lv_l = self.ch_left.tick()
        lv_r = self.ch_right.tick()
        lv_f = self.ch_fwd.tick()

        if self.ch_fwd.is_on:
            emg_l = lv_f
            emg_r = lv_f
        else:
            emg_l = lv_l if self.ch_left.is_on else 0.0
            emg_r = lv_r if self.ch_right.is_on else 0.0

        return emg_l, emg_r

    def update_state_box(self, state):
        cfg = {
            'idle':    ("● STANDBY",       "#405080", "#30405060"),
            'left':    ("◀ GIRO IZQUIERDO", "#1a8fff", "#1a8fff55"),
            'right':   ("▶ GIRO DERECHO",   "#22c88a", "#22c88a55"),
            'forward': ("▲ AVANZANDO",       "#f0a500", "#f0a50055"),
        }
        txt, col, brd = cfg.get(state, cfg['idle'])
        self.state_box.setText(txt)
        self.state_box.setStyleSheet(f"""
            color: {col}; font-size: 11px; font-weight: bold;
            letter-spacing: 1px; border: 1px solid {brd};
            border-radius: 6px; font-family: 'Courier New';
        """)


class ActivationBar(QWidget):
    def __init__(self, label, color, parent=None):
        super().__init__(parent)
        self.setFixedHeight(20)
        self.color = color
        self._value = 0.0

        row = QHBoxLayout(self)
        row.setContentsMargins(0, 0, 0, 0)
        row.setSpacing(6)

        lbl = QLabel(label)
        lbl.setFixedWidth(42)
        lbl.setAlignment(Qt.AlignRight | Qt.AlignVCenter)
        lbl.setStyleSheet("color: #506090; font-size: 9px; font-family: 'Courier New';")
        row.addWidget(lbl)

        self.bar_widget = _BarFill(color)
        row.addWidget(self.bar_widget, 1)

        self.val_label = QLabel("0.00")
        self.val_label.setFixedWidth(34)
        self.val_label.setAlignment(Qt.AlignLeft | Qt.AlignVCenter)
        self.val_label.setStyleSheet("color: #506090; font-size: 9px; font-family: 'Courier New';")
        row.addWidget(self.val_label)

    def set_value(self, v):
        self._value = v
        self.bar_widget.set_value(v)
        self.val_label.setText(f"{v:.2f}")


class _BarFill(QWidget):
    def __init__(self, base_color, parent=None):
        super().__init__(parent)
        self.base_color = base_color
        self._value = 0.0
        self.setFixedHeight(14)

    def set_value(self, v):
        self._value = v
        self.update()

    def _value_to_color(self, v):
        v = abs(v)
        v = min(1.0, max(0.0, v))
        if v < 0.5:
            t = v * 2
            r = int(20 + t * (220 - 20))
            g = int(60 + t * (100))
            b = int(200 - t * 200)
        else:
            t = (v - 0.5) * 2
            r = 255
            g = int(160 - t * 160)
            b = 0
        return QColor(r, g, b)

    def paintEvent(self, event):
        painter = QPainter(self)
        painter.setRenderHint(QPainter.Antialiasing)
        w, h = self.width(), self.height()

        painter.setBrush(QBrush(QColor(25, 35, 60)))
        painter.setPen(Qt.NoPen)
        path = QPainterPath()
        path.addRoundedRect(0, 0, w, h, 3, 3)
        painter.fillPath(path, QColor(25, 35, 60))

        fill_w = abs(self._value) * w
        if fill_w > 1:
            col = self._value_to_color(self._value)
            grad = QLinearGradient(0, 0, fill_w, 0)
            grad.setColorAt(0.0, QColor(col.red() // 2, col.green() // 2, col.blue() // 2))
            grad.setColorAt(1.0, col)
            fill_path = QPainterPath()
            fill_path.addRoundedRect(0, 0, fill_w, h, 3, 3)
            painter.fillPath(fill_path, QBrush(grad))


class NeuralNetworkBarsPanel(QWidget):
    def __init__(self, parent=None):
        super().__init__(parent)
        self._build_ui()

    def _build_ui(self):
        layout = QVBoxLayout(self)
        layout.setContentsMargins(12, 12, 12, 12)
        layout.setSpacing(10)

        title = QLabel("NEURAL NETWORK ACTIVATION")
        title.setAlignment(Qt.AlignCenter)
        title.setStyleSheet("""
            color: #1e64ff; font-size: 11px; font-weight: bold;
            letter-spacing: 2px; padding: 5px;
            border-bottom: 1px solid #1e64ff44;
            font-family: 'Courier New';
        """)
        layout.addWidget(title)

        sub = QLabel("Neural activation ↓")
        sub.setAlignment(Qt.AlignCenter)
        sub.setStyleSheet("color: #304878; font-size: 9px; letter-spacing: 1px; font-family: 'Courier New'; font-style: italic;")
        layout.addWidget(sub)

        self.input_bars = self._make_section(
            "INPUT LAYER  (2 neuronas)",
            [("EMG L", COLORS['accent_blue']), ("EMG R", COLORS['accent_green'])],
            layout
        )

        self.hidden_bars = self._make_section(
            "HIDDEN LAYER  (4 neuronas · tanh)",
            [("H1", QColor(100, 120, 200)),
             ("H2", QColor(100, 120, 200)),
             ("H3", QColor(100, 120, 200)),
             ("H4", QColor(100, 120, 200))],
            layout
        )

        self.output_bars = self._make_section(
            "OUTPUT LAYER  (2 neuronas · sigmoid)",
            [("MOT L", COLORS['accent_blue']), ("MOT R", COLORS['accent_green'])],
            layout
        )

        flow = QLabel("INPUT  →  HIDDEN  →  OUTPUT")
        flow.setAlignment(Qt.AlignCenter)
        flow.setStyleSheet("color: #304060; font-size: 9px; letter-spacing: 2px; font-family: 'Courier New';")
        layout.addWidget(flow)

        layout.addStretch()

    def _make_section(self, title, bar_defs, parent_layout):
        card = QFrame()
        card.setStyleSheet("""
            QFrame {
                background: rgba(22,30,54,200);
                border: 1px solid rgba(40,60,100,140);
                border-radius: 8px;
            }
        """)
        vbox = QVBoxLayout(card)
        vbox.setContentsMargins(10, 8, 10, 8)
        vbox.setSpacing(4)

        sec_title = QLabel(title)
        sec_title.setStyleSheet("color: #506090; font-size: 9px; letter-spacing: 1px; font-family: 'Courier New';")
        vbox.addWidget(sec_title)

        bars = []
        for lbl, col in bar_defs:
            bar = ActivationBar(lbl, col)
            vbox.addWidget(bar)
            bars.append(bar)

        parent_layout.addWidget(card)
        return bars

    def update_activations(self, activations):
        for i, bar in enumerate(self.input_bars):
            bar.set_value(float(activations['input'][i]))
        for i, bar in enumerate(self.hidden_bars):
            bar.set_value(float(activations['hidden'][i]))
        for i, bar in enumerate(self.output_bars):
            bar.set_value(float(activations['output'][i]))


class RobotViz(QWidget):
    STATE_IDLE    = "idle"
    STATE_LEFT    = "left"
    STATE_RIGHT   = "right"
    STATE_FORWARD = "forward"

    def __init__(self, parent=None):
        super().__init__(parent)
        self.setMinimumSize(200, 360)
        self.state = self.STATE_IDLE
        self.angle = 0.0
        self.anim_t = 0.0
        self.wheel_rot = 0.0
        self.motor_left  = 0.0
        self.motor_right = 0.0

    def set_motors(self, ml, mr):
        self.motor_left  = ml
        self.motor_right = mr
        diff  = ml - mr
        total = ml + mr
        if total < 0.14:
            self.state = self.STATE_IDLE
        elif abs(diff) < 0.12:
            self.state = self.STATE_FORWARD
        elif diff > 0:
            self.state = self.STATE_RIGHT
        else:
            self.state = self.STATE_LEFT

    def animate(self):
        self.anim_t += 0.05
        if self.state == self.STATE_LEFT:
            self.angle -= 1.8
            self.wheel_rot += 3.0
        elif self.state == self.STATE_RIGHT:
            self.angle += 1.8
            self.wheel_rot += 3.0
        elif self.state == self.STATE_FORWARD:
            self.wheel_rot += 4.0
        self.update()

    def paintEvent(self, event):
        painter = QPainter(self)
        painter.setRenderHint(QPainter.Antialiasing)
        w, h = self.width(), self.height()
        painter.fillRect(0, 0, w, h, COLORS['bg_panel'])
        self._draw_grid(painter, w, h)
        cx, cy = w // 2, h // 2 + 10
        self._draw_arrows(painter, cx, cy)
        painter.save()
        painter.translate(cx, cy)
        painter.rotate(self.angle)
        self._draw_body(painter)
        painter.restore()
        self._draw_motor_bars(painter, w, h)

    def _draw_grid(self, painter, w, h):
        pen = QPen(QColor(28, 45, 85, 90), 0.5, Qt.DotLine)
        painter.setPen(pen)
        for x in range(0, w, 24):
            painter.drawLine(x, 0, x, h)
        for y in range(0, h, 24):
            painter.drawLine(0, y, w, y)

    def _draw_body(self, painter):
        bw, bh, rx = 54, 70, 8
        shadow = QPainterPath()
        shadow.addRoundedRect(-bw/2+3, -bh/2+3, bw, bh, rx, rx)
        painter.fillPath(shadow, QColor(0, 0, 0, 60))

        body = QPainterPath()
        body.addRoundedRect(-bw/2, -bh/2, bw, bh, rx, rx)
        g = QLinearGradient(-bw/2, -bh/2, bw/2, bh/2)
        g.setColorAt(0.0, QColor(42, 58, 112))
        g.setColorAt(0.5, QColor(26, 37, 80))
        g.setColorAt(1.0, QColor(16, 24, 48))
        painter.fillPath(body, QBrush(g))
        painter.setPen(QPen(QColor(60, 100, 200, 160), 1.5))
        painter.drawPath(body)

        arrow = QPainterPath()
        arrow.moveTo(0, -bh/2-10)
        arrow.lineTo(-7, -bh/2+2)
        arrow.lineTo(7, -bh/2+2)
        arrow.closeSubpath()
        painter.fillPath(arrow, COLORS['accent_blue'])

        painter.setBrush(QBrush(QColor(26, 37, 80)))
        painter.setPen(QPen(QColor(30, 100, 255, 140), 1))
        painter.drawEllipse(QPointF(0, 0), 14, 14)
        painter.setPen(QPen(QColor(30, 140, 255, 100), 0.7))
        painter.drawLine(-9, 0, 9, 0)
        painter.drawLine(0, -9, 0, 9)

        ww, wh = 12, 26
        self._draw_wheel(painter, -bw/2-ww+2, -wh/2, ww, wh, self.motor_left)
        self._draw_wheel(painter, bw/2-2,     -wh/2, ww, wh, self.motor_right)

    def _wheel_color(self, speed):
        if speed > 0.5: return COLORS['accent_green']
        if speed > 0.15: return COLORS['accent_yellow']
        return QColor(42, 58, 106)

    def _draw_wheel(self, painter, x, y, ww, wh, speed):
        col = self._wheel_color(speed)
        path = QPainterPath()
        path.addRoundedRect(x, y, ww, wh, 3, 3)
        painter.fillPath(path, col)
        painter.setPen(QPen(col.lighter(130), 0.5))
        painter.drawPath(path)

        seg = wh / 3
        off = int(self.wheel_rot / 30) % 3
        painter.setPen(QPen(QColor(0, 0, 0, 100), 1.5))
        for i in range(3):
            ly = y + ((i + off) % 3) * seg + seg / 2
            painter.drawLine(int(x+2), int(ly), int(x+ww-2), int(ly))

    def _draw_arrows(self, painter, cx, cy):
        if self.state == self.STATE_IDLE:
            return
        alpha = int(100 + 80 * abs(math.sin(self.anim_t * 2)))

        if self.state == self.STATE_LEFT:
            col = QColor(26, 143, 255, alpha)
            painter.setPen(QPen(col, 2.2))
            painter.setBrush(Qt.NoBrush)
            from PyQt5.QtCore import QRectF
            painter.drawArc(QRectF(cx-78, cy-78, 156, 156), int(68*16), int(124*16))
            self._arrowhead(painter, cx-65, cy+36, -48, col)

        elif self.state == self.STATE_RIGHT:
            col = QColor(34, 200, 138, alpha)
            painter.setPen(QPen(col, 2.2))
            painter.setBrush(Qt.NoBrush)
            from PyQt5.QtCore import QRectF
            painter.drawArc(QRectF(cx-78, cy-78, 156, 156), int(-32*16), int(-124*16))
            self._arrowhead(painter, cx+65, cy+36, 48, col)

        elif self.state == self.STATE_FORWARD:
            col = QColor(240, 165, 0, alpha)
            painter.setPen(QPen(col, 2.2))
            for dx in [-12, 0, 12]:
                painter.drawLine(cx+dx, cy-105, cx+dx, cy-72)
            self._arrowhead(painter, cx, cy-107, 0, col)

    def _arrowhead(self, painter, x, y, angle_deg, color):
        painter.save()
        painter.translate(x, y)
        painter.rotate(angle_deg)
        path = QPainterPath()
        path.moveTo(0, -9)
        path.lineTo(-6, 5)
        path.lineTo(6, 5)
        path.closeSubpath()
        painter.fillPath(path, color)
        painter.restore()

    def _draw_motor_bars(self, painter, w, h):
        font = QFont("Courier New", 8)
        painter.setFont(font)

        painter.setPen(QPen(COLORS['accent_blue'], 1))
        painter.drawText(10, h-46, f"MOT L: {self.motor_left:.2f}")
        bw = int(self.motor_left * 70)
        painter.fillRect(10, h-38, bw, 6, QColor(26, 143, 255, 180))
        painter.setPen(QPen(QColor(40, 80, 120), 0.5))
        painter.drawRect(10, h-38, 70, 6)

        painter.setPen(QPen(COLORS['accent_green'], 1))
        painter.drawText(w-90, h-46, f"MOT R: {self.motor_right:.2f}")
        bw2 = int(self.motor_right * 70)
        painter.fillRect(w-90, h-38, bw2, 6, QColor(34, 200, 138, 180))
        painter.setPen(QPen(QColor(30, 80, 60), 0.5))
        painter.drawRect(w-90, h-38, 70, 6)

    def get_state(self):
        return self.state


class MainWindow(QMainWindow):
    def __init__(self):
        super().__init__()
        self.setWindowTitle("EMG → Red Neuronal → Robot Diferencial")
        self.setMinimumSize(960, 620)
        self.resize(1080, 660)
        self.nn = NeuralNetwork()
        self._build_ui()
        self.timer = QTimer()
        self.timer.timeout.connect(self._tick)
        self.timer.start(33)
        self._center()

    def _center(self):
        screen = QApplication.primaryScreen().geometry()
        self.move((screen.width()-self.width())//2, (screen.height()-self.height())//2)

    def _build_ui(self):
        central = QWidget()
        central.setStyleSheet("""
            QWidget {
                background-color: rgb(10,14,26);
                color: rgb(220,230,255);
                font-family: 'Courier New', monospace;
            }
        """)
        self.setCentralWidget(central)

        root = QVBoxLayout(central)
        root.setContentsMargins(10, 8, 10, 8)
        root.setSpacing(8)

        root.addWidget(self._make_header())

        cols = QHBoxLayout()
        cols.setSpacing(10)

        self.emg_panel = EMGPanel()
        cols.addWidget(self._wrap(self.emg_panel), 2)
        cols.addWidget(self._sep())

        self.nn_panel = NeuralNetworkBarsPanel()
        cols.addWidget(self._wrap(self.nn_panel), 3)
        cols.addWidget(self._sep())

        self.robot_viz = RobotViz()
        cols.addWidget(self._wrap_titled(self.robot_viz, "ROBOT DIFERENCIAL", "Motor decision ↓"), 2)

        root.addLayout(cols, 1)
        root.addWidget(self._make_footer())

    def _make_header(self):
        h = QFrame()
        h.setFixedHeight(56)
        h.setStyleSheet("""
            QFrame {
                background: qlineargradient(x1:0,y1:0,x2:1,y2:0,
                    stop:0 rgba(0,80,160,90), stop:0.5 rgba(0,40,100,50), stop:1 rgba(0,80,160,90));
                border: 1px solid rgba(0,150,255,70);
                border-radius: 8px;
            }
        """)
        hbox = QHBoxLayout(h)
        hbox.setContentsMargins(20, 6, 20, 6)
        t = QLabel("EMG-CONTROLLED DIFFERENTIAL ROBOT")
        t.setStyleSheet("color: #1a8fff; font-size: 16px; font-weight: bold; letter-spacing: 4px;")
        hbox.addWidget(t)
        hbox.addStretch()
        s = QLabel("Neural Network Signal Processing  ·  Academic Demo")
        s.setStyleSheet("color: #304878; font-size: 10px; letter-spacing: 1px;")
        hbox.addWidget(s)
        return h

    def _make_footer(self):
        f = QFrame()
        f.setFixedHeight(32)
        f.setStyleSheet("background: rgba(16,22,40,180); border: 1px solid rgba(40,60,100,130); border-radius: 5px;")
        hbox = QHBoxLayout(f)
        hbox.setContentsMargins(16, 0, 16, 0)
        items = [
            ("⚡ EMG signal", "#1a8fff"),
            ("  →  ", "#304878"),
            ("⬡ Neural activation", "#f0a500"),
            ("  →  ", "#304878"),
            ("⚙ Motor decision", "#22c88a"),
            ("  →  ", "#304878"),
            ("🤖 Robot movement", "#ff6040"),
        ]
        for txt, col in items:
            l = QLabel(txt)
            l.setStyleSheet(f"color: {col}; font-size: 9px; letter-spacing: 1px;")
            hbox.addWidget(l)
        hbox.addStretch()
        v = QLabel("MLP  2→4→2  ·  tanh / sigmoid")
        v.setStyleSheet("color: #202840; font-size: 9px;")
        hbox.addWidget(v)
        return f

    def _wrap(self, widget):
        c = QFrame()
        c.setStyleSheet("""
            QFrame {
                background: rgba(16,22,40,180);
                border: 1px solid rgba(40,60,100,100);
                border-radius: 10px;
            }
        """)
        v = QVBoxLayout(c)
        v.setContentsMargins(2, 2, 2, 2)
        v.addWidget(widget)
        return c

    def _wrap_titled(self, widget, title, sub):
        c = QFrame()
        c.setStyleSheet("""
            QFrame {
                background: rgba(16,22,40,180);
                border: 1px solid rgba(40,60,100,100);
                border-radius: 10px;
            }
        """)
        v = QVBoxLayout(c)
        v.setContentsMargins(4, 4, 4, 4)
        v.setSpacing(2)
        t = QLabel(title)
        t.setAlignment(Qt.AlignCenter)
        t.setStyleSheet("color: #1e64ff; font-size: 11px; font-weight: bold; letter-spacing: 2px; padding: 5px; border-bottom: 1px solid #1e64ff44;")
        v.addWidget(t)
        s = QLabel(sub)
        s.setAlignment(Qt.AlignCenter)
        s.setStyleSheet("color: #304878; font-size: 9px; letter-spacing: 1px; font-style: italic; padding-bottom: 2px;")
        v.addWidget(s)
        v.addWidget(widget, 1)
        return c

    def _sep(self):
        s = QFrame()
        s.setFixedWidth(1)
        s.setStyleSheet("""
            background: qlineargradient(x1:0,y1:0,x2:0,y2:1,
                stop:0 rgba(0,80,160,0), stop:0.3 rgba(0,80,160,120),
                stop:0.7 rgba(0,80,160,120), stop:1 rgba(0,80,160,0));
        """)
        return s

    def _tick(self):
        emg_l, emg_r = self.emg_panel.tick()

        out = self.nn.forward(emg_l, emg_r)
        acts = self.nn.get_all_activations()

        self.nn_panel.update_activations(acts)

        self.robot_viz.set_motors(out[0], out[1])
        self.robot_viz.animate()

        self.emg_panel.update_state_box(self.robot_viz.get_state())


def main():
    app = QApplication(sys.argv)
    app.setApplicationName("EMG Robot Controller")
    app.setAttribute(Qt.AA_UseHighDpiPixmaps, True)
    app.setStyle("Fusion")
    w = MainWindow()
    w.show()
    sys.exit(app.exec_())


if __name__ == "__main__":
    main()
