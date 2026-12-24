
import sys
import numpy as np
from PyQt5.QtWidgets import (
    QApplication, QMainWindow, QWidget, QHBoxLayout, QVBoxLayout,
    QPushButton, QLabel, QFrame, QSizePolicy, QGraphicsDropShadowEffect
)
from PyQt5.QtCore import Qt, QTimer, QRectF, QPointF, pyqtSignal
from PyQt5.QtGui import (
    QPainter, QColor, QPen, QBrush, QFont, QLinearGradient,
    QPainterPath, QRadialGradient, QFontDatabase
)
import math
import random



COLORS = {
    'bg_dark':      QColor(10, 14, 26),
    'bg_panel':     QColor(16, 22, 40),
    'bg_card':      QColor(22, 30, 54),
    'accent_cyan':  QColor(0, 210, 255),
    'accent_blue':  QColor(30, 100, 255),
    'accent_green': QColor(0, 255, 150),
    'accent_red':   QColor(255, 60, 80),
    'accent_yellow':QColor(255, 200, 0),
    'text_primary': QColor(220, 230, 255),
    'text_secondary':QColor(100, 120, 180),
    'border':       QColor(40, 60, 100),
    'neuron_low':   QColor(20, 50, 150),
    'neuron_mid':   QColor(180, 120, 0),
    'neuron_high':  QColor(220, 40, 40),
}



class NeuralNetwork:
    """
    Red neuronal multicapa simple con:
    - 2 entradas: EMG izquierdo, EMG derecho
    - 4 neuronas ocultas
    - 2 salidas: motor izquierdo, motor derecho
    """
    
    def __init__(self):
        # Arquitectura: 2 → 4 → 2
        self.input_size = 2
        self.hidden_size = 4
        self.output_size = 2
        
        # Inicializar pesos con valores predefinidos para comportamiento predecible
        # Pesos capa de entrada → capa oculta (shape: 4x2)
        self.W1 = np.array([
            [ 0.8, -0.3],
            [-0.4,  0.9],
            [ 0.6,  0.7],
            [-0.5,  0.5]
        ])
        
        # Sesgos capa oculta
        self.b1 = np.array([0.1, -0.1, 0.2, 0.0])
        
        # Pesos capa oculta → salida (shape: 2x4)
        self.W2 = np.array([
            [ 0.7, -0.6,  0.8, -0.4],
            [-0.5,  0.8, -0.3,  0.7]
        ])
        
        # Sesgos capa de salida
        self.b2 = np.array([0.0, 0.0])
        
        # Almacenar activaciones para visualización
        self.input_activations  = np.zeros(2)
        self.hidden_activations = np.zeros(4)
        self.output_activations = np.zeros(2)
    
    def tanh(self, x):
        """Función de activación tangente hiperbólica: suave y acotada entre -1 y 1"""
        return np.tanh(x)
    
    def forward(self, emg_left, emg_right):
        """
        Propagación hacia adelante (forward pass)
        Entradas: valores EMG normalizados entre 0 y 1
        Salidas: activaciones de motores entre 0 y 1
        """
        # Capa de entrada
        x = np.array([emg_left, emg_right])
        self.input_activations = x
        
        # Capa oculta: z = W1·x + b1, luego aplicar tanh
        z1 = np.dot(self.W1, x) + self.b1
        self.hidden_activations = self.tanh(z1)
        
        # Capa de salida: z = W2·h + b2, luego normalizar a [0,1]
        z2 = np.dot(self.W2, self.hidden_activations) + self.b2
        # Usamos sigmoid para obtener valores [0, 1]
        self.output_activations = 1 / (1 + np.exp(-z2))
        
        return self.output_activations
    
    def get_all_activations(self):
        """Retorna todas las activaciones actuales para visualización"""
        return {
            'input':  self.input_activations,
            'hidden': self.hidden_activations,
            'output': self.output_activations
        }


# =====================================================================
# WIDGET: Gráfico de señal EMG
# Muestra una señal electromiográfica simulada en tiempo real
# =====================================================================
class EMGSignalWidget(QWidget):
    """
    Widget que dibuja una señal EMG simulada como onda dinámica.
    La señal decae con el tiempo simulando la relajación muscular.
    """
    
    def __init__(self, color, parent=None):
        super().__init__(parent)
        self.color = color
        self.setMinimumSize(180, 70)
        
        # Buffer de muestras de la señal
        self.signal_data = [0.0] * 60
        self.active = False
        self.decay = 0.0  # Factor de decaimiento de la señal
    
    def activate(self):
        """Genera una ráfaga de señal EMG"""
        self.active = True
        self.decay = 1.0
    
    def update_signal(self):
        """Actualiza el buffer de señal (llamado por QTimer)"""
        if self.active:
            # Generar muestra EMG: señal con ruido gaussiano
            base = self.decay * 0.8
            noise = random.gauss(0, 0.15) * self.decay
            new_sample = min(1.0, max(0.0, base + noise + abs(random.gauss(0, 0.1))))
            self.decay *= 0.97  # Decaimiento exponencial
            
            if self.decay < 0.05:
                self.active = False
                self.decay = 0.0
        else:
            # Señal de ruido de fondo (baseline)
            new_sample = abs(random.gauss(0, 0.02))
        
        # Desplazar buffer y agregar nueva muestra
        self.signal_data.pop(0)
        self.signal_data.append(new_sample)
        self.update()
    
    def get_current_level(self):
        """Retorna el nivel actual de la señal para la red neuronal"""
        return max(self.signal_data[-5:]) if self.active else 0.0
    
    def paintEvent(self, event):
        """Dibuja la señal EMG como osciloscopio"""
        painter = QPainter(self)
        painter.setRenderHint(QPainter.Antialiasing)
        
        w, h = self.width(), self.height()
        
        # Fondo del osciloscopio
        painter.fillRect(0, 0, w, h, QColor(5, 10, 20))
        
        # Líneas de cuadrícula
        pen = QPen(QColor(20, 40, 60), 1, Qt.DotLine)
        painter.setPen(pen)
        for i in range(1, 4):
            y = int(h * i / 4)
            painter.drawLine(0, y, w, y)
        
        # Línea de referencia central
        pen = QPen(QColor(30, 60, 80), 1)
        painter.setPen(pen)
        painter.drawLine(0, h//2, w, h//2)
        
        # Dibujar señal EMG
        if len(self.signal_data) < 2:
            return
        
        path = QPainterPath()
        step = w / (len(self.signal_data) - 1)
        
        for i, val in enumerate(self.signal_data):
            x = i * step
            # Señal centrada verticalmente, amplificada
            y = h/2 - val * (h * 0.45)
            if i == 0:
                path.moveTo(x, y)
            else:
                path.lineTo(x, y)
        
        # Color de la señal con brillo según activación
        alpha = 200 if self.active else 120
        pen = QPen(QColor(self.color.red(), self.color.green(), 
                          self.color.blue(), alpha), 2)
        painter.setPen(pen)
        painter.drawPath(path)
        
        # Efecto de brillo en señal activa
        if self.active:
            glow_pen = QPen(QColor(self.color.red(), self.color.green(),
                                   self.color.blue(), 40), 6)
            painter.setPen(glow_pen)
            painter.drawPath(path)


# =====================================================================
# WIDGET: Panel de señales EMG (izquierdo)
# =====================================================================
class EMGPanel(QWidget):
    """
    Panel izquierdo con los dos bloques de entrada EMG.
    Emite señales cuando el usuario activa un EMG.
    """
    emg_activated = pyqtSignal(str, float)  # (lado, nivel)
    
    def __init__(self, parent=None):
        super().__init__(parent)
        self.setMinimumWidth(220)
        self._build_ui()
    
    def _build_ui(self):
        layout = QVBoxLayout(self)
        layout.setSpacing(16)
        layout.setContentsMargins(12, 12, 12, 12)
        
        # Título del panel
        title = QLabel("EMG INPUT")
        title.setAlignment(Qt.AlignCenter)
        title.setStyleSheet("""
            color: #00D2FF;
            font-size: 13px;
            font-weight: bold;
            letter-spacing: 3px;
            padding: 6px;
            border-bottom: 1px solid #00D2FF;
        """)
        layout.addWidget(title)
        
        subtitle = QLabel("EMG signal")
        subtitle.setAlignment(Qt.AlignCenter)
        subtitle.setStyleSheet("color: #4060A0; font-size: 10px; letter-spacing: 2px;")
        layout.addWidget(subtitle)
        
        layout.addSpacing(8)
        
        # Bloque EMG Izquierdo
        left_card = self._create_emg_block(
            "BRAZO IZQUIERDO", "LEFT EMG", 
            COLORS['accent_cyan'], "left"
        )
        layout.addWidget(left_card)
        
        layout.addSpacing(12)
        
        # Bloque EMG Derecho
        right_card = self._create_emg_block(
            "BRAZO DERECHO", "RIGHT EMG",
            COLORS['accent_green'], "right"
        )
        layout.addWidget(right_card)
        
        layout.addStretch()
        
        # Leyenda de flujo
        flow_label = QLabel("↓  Señal → Red Neuronal")
        flow_label.setAlignment(Qt.AlignCenter)
        flow_label.setStyleSheet("color: #304880; font-size: 10px; font-style: italic;")
        layout.addWidget(flow_label)
    
    def _create_emg_block(self, title, subtitle, color, side):
        """Crea un bloque visual para un canal EMG"""
        card = QFrame()
        card.setFrameShape(QFrame.NoFrame)
        card.setStyleSheet(f"""
            QFrame {{
                background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                    stop:0 rgba(22,30,54,255), stop:1 rgba(12,18,36,255));
                border: 1px solid rgba(40,80,140,180);
                border-radius: 10px;
                padding: 8px;
            }}
        """)
        
        vbox = QVBoxLayout(card)
        vbox.setSpacing(6)
        vbox.setContentsMargins(10, 10, 10, 10)
        
        # Título
        lbl = QLabel(title)
        lbl.setStyleSheet(f"color: rgb({color.red()},{color.green()},{color.blue()}); "
                          f"font-size: 11px; font-weight: bold; letter-spacing: 1px;")
        vbox.addWidget(lbl)
        
        sub = QLabel(subtitle)
        sub.setStyleSheet("color: #4060A0; font-size: 9px; letter-spacing: 1px;")
        vbox.addWidget(sub)
        
        # Widget de señal EMG
        signal_widget = EMGSignalWidget(color)
        signal_widget.setFixedHeight(65)
        vbox.addWidget(signal_widget)
        
        # Nivel de activación
        level_label = QLabel("Nivel: 0.00")
        level_label.setStyleSheet("color: #6080C0; font-size: 10px;")
        level_label.setAlignment(Qt.AlignCenter)
        vbox.addWidget(level_label)
        
        # Botón de activación
        btn = QPushButton(f"▶  Activar EMG {title.split()[1].capitalize()}")
        btn.setFixedHeight(38)
        btn.setStyleSheet(f"""
            QPushButton {{
                background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                    stop:0 rgba({color.red()//3},{color.green()//3},{color.blue()//3},200),
                    stop:1 rgba({color.red()//2},{color.green()//2},{color.blue()//2},200));
                color: rgb({color.red()},{color.green()},{color.blue()});
                border: 1px solid rgba({color.red()},{color.green()},{color.blue()},150);
                border-radius: 6px;
                font-size: 11px;
                font-weight: bold;
                letter-spacing: 1px;
            }}
            QPushButton:hover {{
                background: rgba({color.red()//2},{color.green()//2},{color.blue()//2},220);
                border: 1px solid rgb({color.red()},{color.green()},{color.blue()});
            }}
            QPushButton:pressed {{
                background: rgba({color.red()},{color.green()},{color.blue()},100);
            }}
        """)
        
        # Guardar referencias para acceso externo
        if side == "left":
            self.left_signal = signal_widget
            self.left_level_label = level_label
            self.left_btn = btn
        else:
            self.right_signal = signal_widget
            self.right_level_label = level_label
            self.right_btn = btn
        
        btn.clicked.connect(lambda checked, s=side: self._on_activate(s))
        vbox.addWidget(btn)
        
        return card
    
    def _on_activate(self, side):
        """Callback al presionar botón EMG"""
        if side == "left":
            self.left_signal.activate()
            level = 0.85 + random.uniform(-0.1, 0.1)
            self.emg_activated.emit("left", level)
        else:
            self.right_signal.activate()
            level = 0.85 + random.uniform(-0.1, 0.1)
            self.emg_activated.emit("right", level)
    
    def update_signals(self):
        """Actualiza las señales EMG (llamado por timer)"""
        self.left_signal.update_signal()
        self.right_signal.update_signal()
        
        l = self.left_signal.get_current_level()
        r = self.right_signal.get_current_level()
        self.left_level_label.setText(f"Nivel: {l:.2f}")
        self.right_level_label.setText(f"Nivel: {r:.2f}")


# =====================================================================
# WIDGET: Visualización de la Red Neuronal (panel central)
# =====================================================================
class NeuralNetworkViz(QWidget):
    """
    Visualización gráfica de la red neuronal.
    Muestra neuronas como círculos y conexiones como líneas,
    con colores que indican el nivel de activación.
    """
    
    def __init__(self, parent=None):
        super().__init__(parent)
        self.setMinimumSize(320, 400)
        
        # Activaciones de cada capa (valores entre -1 y 1)
        self.activations = {
            'input':  np.zeros(2),
            'hidden': np.zeros(4),
            'output': np.zeros(2)
        }
        
        # Factor de animación (para efecto de pulso)
        self.pulse = 0.0
        self.pulse_dir = 1
        
        # Etiquetas de neuronas
        self.input_labels  = ["EMG L", "EMG R"]
        self.hidden_labels = [f"H{i+1}" for i in range(4)]
        self.output_labels = ["MOT L", "MOT R"]
    
    def update_activations(self, activations):
        """Actualiza los valores de activación y redibuja"""
        self.activations = activations
        self.pulse = 0.0
        self.update()
    
    def animate_pulse(self):
        """Anima el pulso de las neuronas activas"""
        self.pulse += 0.08 * self.pulse_dir
        if self.pulse > 1.0:
            self.pulse_dir = -1
        elif self.pulse < 0.0:
            self.pulse_dir = 1
        self.update()
    
    def _activation_to_color(self, val):
        """
        Mapea un valor de activación a un color:
        azul (bajo) → amarillo (medio) → rojo (alto)
        """
        val = abs(float(val))
        val = min(1.0, max(0.0, val))
        
        if val < 0.5:
            # Azul → Amarillo
            t = val * 2
            r = int(20  + t * (255 - 20))
            g = int(50  + t * (200 - 50))
            b = int(200 - t * (200 - 0))
        else:
            # Amarillo → Rojo
            t = (val - 0.5) * 2
            r = 255
            g = int(200 - t * 200)
            b = 0
        
        return QColor(r, g, b)
    
    def _get_neuron_positions(self):
        """Calcula las posiciones (x,y) de cada neurona en el canvas"""
        w, h = self.width(), self.height()
        margin_top = 80
        margin_bottom = 40
        usable_h = h - margin_top - margin_bottom
        
        layers = [
            (w * 0.18, 2),   # Entrada: 2 neuronas
            (w * 0.50, 4),   # Oculta: 4 neuronas
            (w * 0.82, 2),   # Salida: 2 neuronas
        ]
        
        positions = []
        for (x, n) in layers:
            layer_pos = []
            for i in range(n):
                y = margin_top + usable_h * (i + 1) / (n + 1)
                layer_pos.append(QPointF(x, y))
            positions.append(layer_pos)
        
        return positions
    
    def paintEvent(self, event):
        """Renderiza la red neuronal completa"""
        painter = QPainter(self)
        painter.setRenderHint(QPainter.Antialiasing)
        
        w, h = self.width(), self.height()
        
        # Fondo
        painter.fillRect(0, 0, w, h, COLORS['bg_panel'])
        
        positions = self._get_neuron_positions()
        
        # ── Dibujar conexiones (líneas entre capas) ──────────────
        self._draw_connections(painter, positions)
        
        # ── Dibujar neuronas ──────────────────────────────────────
        radius = min(22, w // 18)
        
        all_layers = [
            (positions[0], self.activations['input'],  self.input_labels),
            (positions[1], self.activations['hidden'], self.hidden_labels),
            (positions[2], self.activations['output'], self.output_labels),
        ]
        
        for layer_pos, layer_act, labels in all_layers:
            for i, (pos, act) in enumerate(zip(layer_pos, layer_act)):
                self._draw_neuron(painter, pos, act, radius, labels[i])
        
        # ── Etiquetas de capas ───────────────────────────────────
        self._draw_layer_labels(painter, positions)
        
        # ── Título del panel ─────────────────────────────────────
        self._draw_title(painter, w)
    
    def _draw_connections(self, painter, positions):
        """Dibuja las conexiones (sinapsis) entre capas"""
        # Obtener pesos normalizados para el grosor/color de las líneas
        act_in  = self.activations['input']
        act_hid = self.activations['hidden']
        act_out = self.activations['output']
        
        # Conexiones entrada → oculta
        for i, pos_i in enumerate(positions[0]):
            for j, pos_j in enumerate(positions[1]):
                strength = abs(act_in[i]) * abs(act_hid[j])
                alpha = int(30 + strength * 180)
                width = 1 + strength * 2.5
                pen = QPen(QColor(60, 120, 220, alpha), width)
                painter.setPen(pen)
                painter.drawLine(pos_i, pos_j)
        
        # Conexiones oculta → salida
        for i, pos_i in enumerate(positions[1]):
            for j, pos_j in enumerate(positions[2]):
                strength = abs(act_hid[i]) * abs(act_out[j])
                alpha = int(30 + strength * 180)
                width = 1 + strength * 2.5
                pen = QPen(QColor(0, 200, 140, alpha), width)
                painter.setPen(pen)
                painter.drawLine(pos_i, pos_j)
    
    def _draw_neuron(self, painter, pos, activation, radius, label):
        """Dibuja una neurona individual con su color de activación"""
        color = self._activation_to_color(activation)
        val   = abs(float(activation))
        
        # Halo de brillo (efecto glow)
        glow_r = int(radius * 1.8 + self.pulse * radius * 0.4 * val)
        glow = QRadialGradient(pos.x(), pos.y(), glow_r)
        glow.setColorAt(0.0, QColor(color.red(), color.green(), color.blue(), 
                                     int(80 * val + self.pulse * 40 * val)))
        glow.setColorAt(1.0, QColor(0, 0, 0, 0))
        painter.setBrush(QBrush(glow))
        painter.setPen(Qt.NoPen)
        painter.drawEllipse(pos, glow_r, glow_r)
        
        # Círculo principal de la neurona
        grad = QRadialGradient(pos.x() - radius*0.3, pos.y() - radius*0.3, radius)
        lighter = color.lighter(130)
        grad.setColorAt(0.0, lighter)
        grad.setColorAt(1.0, color.darker(150))
        painter.setBrush(QBrush(grad))
        
        # Borde con brillo proporcional a activación
        border_alpha = int(150 + val * 105)
        pen = QPen(QColor(color.red(), color.green(), color.blue(), border_alpha), 2)
        painter.setPen(pen)
        painter.drawEllipse(pos, radius, radius)
        
        # Texto del valor de activación (dentro del círculo)
        painter.setPen(QPen(QColor(255, 255, 255, 220), 1))
        font = QFont("Courier New", max(6, radius // 3))
        font.setBold(True)
        painter.setFont(font)
        painter.drawText(
            QRectF(pos.x()-radius, pos.y()-radius/2, radius*2, radius),
            Qt.AlignCenter, f"{float(activation):.2f}"
        )
        
        # Etiqueta debajo de la neurona
        painter.setPen(QPen(COLORS['text_secondary'], 1))
        font2 = QFont("Courier New", 8)
        painter.setFont(font2)
        painter.drawText(
            QRectF(pos.x()-radius*1.5, pos.y()+radius+2, radius*3, 16),
            Qt.AlignCenter, label
        )
    
    def _draw_layer_labels(self, painter, positions):
        """Dibuja etiquetas de cada capa arriba de las neuronas"""
        labels = ["INPUT\n(EMG)", "HIDDEN\nLAYER", "OUTPUT\n(MOTOR)"]
        colors = [COLORS['accent_cyan'], COLORS['accent_yellow'], COLORS['accent_green']]
        
        for i, (label, color) in enumerate(zip(labels, colors)):
            if positions[i]:
                x = positions[i][0].x()
                pen = QPen(color, 1)
                painter.setPen(pen)
                font = QFont("Courier New", 9)
                font.setBold(True)
                painter.setFont(font)
                painter.drawText(
                    QRectF(x - 50, 8, 100, 40),
                    Qt.AlignCenter | Qt.AlignTop,
                    label
                )
                # Línea decorativa bajo la etiqueta
                pen2 = QPen(QColor(color.red(), color.green(), color.blue(), 80), 1)
                painter.setPen(pen2)
                painter.drawLine(int(x-30), 48, int(x+30), 48)
    
    def _draw_title(self, painter, w):
        """Dibuja el título del panel central"""
        painter.setPen(QPen(COLORS['accent_blue'], 1))
        font = QFont("Courier New", 12)
        font.setBold(True)
        painter.setFont(font)


# =====================================================================
# WIDGET: Visualización del Robot Diferencial (panel derecho)
# =====================================================================
class RobotViz(QWidget):
    """
    Visualiza un robot diferencial visto desde arriba.
    Muestra animaciones de giro izquierda, derecha o avance.
    """
    
    # Estados posibles del robot
    STATE_IDLE  = "idle"
    STATE_LEFT  = "left"
    STATE_RIGHT = "right"
    STATE_FWD   = "forward"
    
    def __init__(self, parent=None):
        super().__init__(parent)
        self.setMinimumSize(220, 400)
        
        self.state = self.STATE_IDLE
        self.angle = 0.0          # Ángulo de orientación del robot
        self.anim_t = 0.0         # Tiempo de animación
        self.wheel_rot = 0.0      # Rotación de las ruedas
        
        # Velocidades de motores [izquierdo, derecho] (0 a 1)
        self.motor_left  = 0.0
        self.motor_right = 0.0
    
    def set_state(self, motor_left, motor_right):
        """
        Actualiza el estado del robot según salidas de la red neuronal.
        Determina si gira, avanza o está parado.
        """
        self.motor_left  = motor_left
        self.motor_right = motor_right
        
        diff = motor_left - motor_right
        total = motor_left + motor_right
        
        if total < 0.2:
            self.state = self.STATE_IDLE
        elif abs(diff) < 0.15:
            self.state = self.STATE_FWD if total > 0.5 else self.STATE_IDLE
        elif diff > 0:
            # Motor izquierdo más rápido → gira a la derecha
            self.state = self.STATE_RIGHT
        else:
            # Motor derecho más rápido → gira a la izquierda
            self.state = self.STATE_LEFT
        
        self.update()
    
    def animate(self):
        """Actualiza la animación del robot (llamado por QTimer)"""
        self.anim_t += 0.05
        
        if self.state == self.STATE_LEFT:
            self.angle -= 2.0
            self.wheel_rot += 3.0
        elif self.state == self.STATE_RIGHT:
            self.angle += 2.0
            self.wheel_rot += 3.0
        elif self.state == self.STATE_FWD:
            self.wheel_rot += 4.0
        
        self.update()
    
    def paintEvent(self, event):
        """Renderiza el robot y su entorno"""
        painter = QPainter(self)
        painter.setRenderHint(QPainter.Antialiasing)
        
        w, h = self.width(), self.height()
        
        # Fondo con rejilla
        painter.fillRect(0, 0, w, h, COLORS['bg_panel'])
        self._draw_grid(painter, w, h)
        
        # Centro del robot
        cx, cy = w // 2, h // 2 + 20
        
        # Dibujar flechas de movimiento
        self._draw_movement_arrows(painter, cx, cy)
        
        # Dibujar robot (con transformación de rotación)
        painter.save()
        painter.translate(cx, cy)
        painter.rotate(self.angle)
        self._draw_robot(painter)
        painter.restore()
        
        # Información de motores
        self._draw_motor_info(painter, w, h)
        
        # Título
        self._draw_title(painter, w)
    
    def _draw_grid(self, painter, w, h):
        """Dibuja una rejilla de fondo estilo tablero"""
        pen = QPen(QColor(30, 45, 70), 1, Qt.DotLine)
        painter.setPen(pen)
        step = 30
        for x in range(0, w, step):
            painter.drawLine(x, 0, x, h)
        for y in range(0, h, step):
            painter.drawLine(0, y, w, y)
    
    def _draw_robot(self, painter):
        """Dibuja el cuerpo del robot diferencial (vista superior)"""
        # Cuerpo principal del carrito
        body_w, body_h = 60, 80
        
        # Sombra
        shadow = QPainterPath()
        shadow.addRoundedRect(-body_w/2+3, -body_h/2+3, body_w, body_h, 8, 8)
        painter.fillPath(shadow, QColor(0, 0, 0, 80))
        
        # Cuerpo
        body_path = QPainterPath()
        body_path.addRoundedRect(-body_w/2, -body_h/2, body_w, body_h, 8, 8)
        
        grad = QLinearGradient(-body_w/2, -body_h/2, body_w/2, body_h/2)
        grad.setColorAt(0.0, QColor(50, 70, 120))
        grad.setColorAt(0.5, QColor(30, 50, 90))
        grad.setColorAt(1.0, QColor(20, 35, 70))
        painter.setBrush(QBrush(grad))
        painter.setPen(QPen(QColor(80, 120, 200), 2))
        painter.drawPath(body_path)
        
        # Indicador de frente (flecha)
        arrow = QPainterPath()
        arrow.moveTo(0, -body_h/2 - 12)
        arrow.lineTo(-8, -body_h/2 + 2)
        arrow.lineTo(8, -body_h/2 + 2)
        arrow.closeSubpath()
        painter.fillPath(arrow, COLORS['accent_cyan'])
        
        # Círculo central (procesador)
        painter.setBrush(QBrush(QColor(40, 80, 160)))
        painter.setPen(QPen(COLORS['accent_blue'], 1))
        painter.drawEllipse(-18, -18, 36, 36)
        
        # Cruz en el círculo
        painter.setPen(QPen(COLORS['accent_cyan'], 1))
        painter.drawLine(-12, 0, 12, 0)
        painter.drawLine(0, -12, 0, 12)
        
        # ── Ruedas ────────────────────────────────────────────────
        wheel_w, wheel_h = 14, 34
        
        # Determinar color de ruedas según velocidad
        def wheel_color(speed):
            if speed > 0.6:
                return QColor(0, 220, 100)
            elif speed > 0.2:
                return QColor(180, 160, 0)
            else:
                return QColor(60, 80, 120)
        
        # Rueda izquierda
        self._draw_wheel(painter, -body_w/2 - wheel_w + 2, -wheel_h/2,
                          wheel_w, wheel_h, wheel_color(self.motor_left))
        
        # Rueda derecha
        self._draw_wheel(painter, body_w/2 - 2, -wheel_h/2,
                          wheel_w, wheel_h, wheel_color(self.motor_right))
    
    def _draw_wheel(self, painter, x, y, w, h, color):
        """Dibuja una rueda con efecto de rotación"""
        painter.setBrush(QBrush(color))
        painter.setPen(QPen(color.lighter(140), 1))
        painter.drawRoundedRect(int(x), int(y), int(w), int(h), 3, 3)
        
        # Líneas de rotación en la rueda
        rot_lines = int(self.wheel_rot / 30) % 3
        pen = QPen(QColor(0, 0, 0, 120), 2)
        painter.setPen(pen)
        segment = h / 3
        for i in range(3):
            yi = y + ((i + rot_lines) % 3) * segment
            painter.drawLine(int(x+2), int(yi + segment/2), 
                             int(x+w-2), int(yi + segment/2))
    
    def _draw_movement_arrows(self, painter, cx, cy):
        """Dibuja flechas indicando la dirección de movimiento"""
        if self.state == self.STATE_IDLE:
            return
        
        alpha = int(120 + 80 * abs(math.sin(self.anim_t * 2)))
        
        if self.state == self.STATE_LEFT:
            color = QColor(0, 210, 255, alpha)
            # Flecha curva hacia la izquierda
            pen = QPen(color, 3)
            painter.setPen(pen)
            rect = QRectF(cx - 80, cy - 80, 160, 160)
            painter.drawArc(rect, 90 * 16, 120 * 16)
            # Punta de flecha
            painter.setBrush(QBrush(color))
            self._draw_arrowhead(painter, cx - 40, cy - 80, -30, color)
            
        elif self.state == self.STATE_RIGHT:
            color = QColor(0, 255, 150, alpha)
            pen = QPen(color, 3)
            painter.setPen(pen)
            rect = QRectF(cx - 80, cy - 80, 160, 160)
            painter.drawArc(rect, 30 * 16, -120 * 16)
            self._draw_arrowhead(painter, cx + 40, cy - 80, 30, color)
            
        elif self.state == self.STATE_FWD:
            color = QColor(255, 200, 0, alpha)
            pen = QPen(color, 3)
            painter.setPen(pen)
            for offset in [-15, 0, 15]:
                painter.drawLine(cx + offset, cy - 120, cx + offset, cy - 80)
            # Punta de flecha
            self._draw_arrowhead(painter, cx, cy - 120, 0, color)
    
    def _draw_arrowhead(self, painter, x, y, angle_deg, color):
        """Dibuja la punta de una flecha"""
        painter.save()
        painter.translate(x, y)
        painter.rotate(angle_deg)
        path = QPainterPath()
        path.moveTo(0, -10)
        path.lineTo(-7, 5)
        path.lineTo(7, 5)
        path.closeSubpath()
        painter.fillPath(path, color)
        painter.restore()
    
    def _draw_motor_info(self, painter, w, h):
        """Muestra los valores de velocidad de los motores"""
        font = QFont("Courier New", 9)
        painter.setFont(font)
        
        # Motor izquierdo
        painter.setPen(QPen(COLORS['accent_cyan'], 1))
        painter.drawText(10, h - 50, f"MOT L: {self.motor_left:.2f}")
        bar_w = int(self.motor_left * 60)
        painter.fillRect(10, h - 42, bar_w, 8, 
                         QColor(0, 210, 255, 180))
        painter.setPen(QPen(QColor(40, 80, 120), 1))
        painter.drawRect(10, h - 42, 60, 8)
        
        # Motor derecho
        painter.setPen(QPen(COLORS['accent_green'], 1))
        painter.drawText(w - 90, h - 50, f"MOT R: {self.motor_right:.2f}")
        bar_w2 = int(self.motor_right * 60)
        painter.fillRect(w - 90, h - 42, bar_w2, 8,
                         QColor(0, 255, 150, 180))
        painter.setPen(QPen(QColor(30, 80, 60), 1))
        painter.drawRect(w - 90, h - 42, 60, 8)
        
        # Estado actual
        state_text = {
            self.STATE_IDLE:  "● STANDBY",
            self.STATE_LEFT:  "◀ GIRO IZQ",
            self.STATE_RIGHT: "▶ GIRO DER",
            self.STATE_FWD:   "▲ AVANZANDO"
        }.get(self.state, "")
        
        state_color = {
            self.STATE_IDLE:  QColor(80, 100, 160),
            self.STATE_LEFT:  COLORS['accent_cyan'],
            self.STATE_RIGHT: COLORS['accent_green'],
            self.STATE_FWD:   COLORS['accent_yellow'],
        }.get(self.state, COLORS['text_secondary'])
        
        font2 = QFont("Courier New", 10)
        font2.setBold(True)
        painter.setFont(font2)
        painter.setPen(QPen(state_color, 1))
        painter.drawText(QRectF(0, h-22, w, 20), Qt.AlignCenter, state_text)
    
    def _draw_title(self, painter, w):
        """Título del panel del robot"""
        pass  # El título se pone en el panel contenedor


# =====================================================================
# VENTANA PRINCIPAL
# =====================================================================
class MainWindow(QMainWindow):
    """
    Ventana principal de la aplicación.
    Integra todos los paneles y coordina la lógica.
    """
    
    def __init__(self):
        super().__init__()
        self.setWindowTitle("EMG → Red Neuronal → Robot Diferencial")
        self.setMinimumSize(950, 620)
        self.resize(1100, 680)
        
        # Instanciar la red neuronal
        self.nn = NeuralNetwork()
        
        # Construir la interfaz
        self._build_ui()
        
        # Timer principal: actualiza señales y animación (~30 FPS)
        self.timer = QTimer()
        self.timer.timeout.connect(self._on_tick)
        self.timer.start(33)  # ~30 FPS
        
        # Estado de la última señal EMG
        self.last_emg = {'left': 0.0, 'right': 0.0}
        
        # Centrar ventana
        self._center_window()
    
    def _center_window(self):
        """Centra la ventana en la pantalla"""
        screen = QApplication.primaryScreen().geometry()
        x = (screen.width()  - self.width())  // 2
        y = (screen.height() - self.height()) // 2
        self.move(x, y)
    
    def _build_ui(self):
        """Construye el layout principal de tres paneles"""
        # Widget central
        central = QWidget()
        central.setStyleSheet(f"""
            QWidget {{
                background-color: rgb({COLORS['bg_dark'].red()},
                                      {COLORS['bg_dark'].green()},
                                      {COLORS['bg_dark'].blue()});
                color: rgb({COLORS['text_primary'].red()},
                           {COLORS['text_primary'].green()},
                           {COLORS['text_primary'].blue()});
                font-family: 'Courier New', monospace;
            }}
        """)
        self.setCentralWidget(central)
        
        # Layout principal horizontal
        main_layout = QVBoxLayout(central)
        main_layout.setContentsMargins(10, 8, 10, 8)
        main_layout.setSpacing(8)
        
        # ── Header ─────────────────────────────────────────────────
        header = self._build_header()
        main_layout.addWidget(header)
        
        # ── Tres columnas ──────────────────────────────────────────
        columns = QHBoxLayout()
        columns.setSpacing(10)
        
        # Panel EMG (izquierdo)
        self.emg_panel = EMGPanel()
        self.emg_panel.emg_activated.connect(self._on_emg_activated)
        emg_container = self._wrap_panel(self.emg_panel, "")
        columns.addWidget(emg_container, 2)
        
        # Separador
        columns.addWidget(self._make_separator())
        
        # Panel Red Neuronal (central)
        self.nn_viz = NeuralNetworkViz()
        nn_container = self._wrap_panel(self.nn_viz, "NEURAL NETWORK ACTIVATION\n「 Neural activation 」")
        columns.addWidget(nn_container, 3)
        
        # Separador
        columns.addWidget(self._make_separator())
        
        # Panel Robot (derecho)
        self.robot_viz = RobotViz()
        robot_container = self._wrap_panel(self.robot_viz, "ROBOT DIFERENCIAL\n「 Motor decision 」")
        columns.addWidget(robot_container, 2)
        
        main_layout.addLayout(columns, 1)
        
        # ── Footer con flujo de información ──────────────────────
        footer = self._build_footer()
        main_layout.addWidget(footer)
    
    def _build_header(self):
        """Construye el header con título principal"""
        header = QFrame()
        header.setFixedHeight(60)
        header.setStyleSheet("""
            QFrame {
                background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                    stop:0 rgba(0,80,160,100),
                    stop:0.5 rgba(0,40,100,60),
                    stop:1 rgba(0,80,160,100));
                border: 1px solid rgba(0,150,255,80);
                border-radius: 8px;
            }
        """)
        
        hbox = QHBoxLayout(header)
        hbox.setContentsMargins(20, 8, 20, 8)
        
        # Título principal
        title = QLabel("EMG-CONTROLLED DIFFERENTIAL ROBOT")
        title.setStyleSheet("""
            color: #00D2FF;
            font-size: 18px;
            font-weight: bold;
            letter-spacing: 4px;
        """)
        hbox.addWidget(title)
        
        hbox.addStretch()
        
        # Subtítulo
        sub = QLabel("Neural Network Signal Processing  ·  Academic Demo")
        sub.setStyleSheet("color: #304878; font-size: 10px; letter-spacing: 2px;")
        hbox.addWidget(sub)
        
        return header
    
    def _build_footer(self):
        """Construye el footer con el flujo de información"""
        footer = QFrame()
        footer.setFixedHeight(36)
        footer.setStyleSheet("""
            QFrame {
                background: rgba(16,22,40,200);
                border: 1px solid rgba(40,60,100,150);
                border-radius: 6px;
            }
        """)
        
        hbox = QHBoxLayout(footer)
        hbox.setContentsMargins(20, 4, 20, 4)
        
        flow_items = [
            ("⚡ EMG signal", "#00D2FF"),
            ("  →  ", "#304878"),
            ("⬡ Neural activation", "#FFCC00"),
            ("  →  ", "#304878"),
            ("⚙ Motor decision", "#00FF96"),
            ("  →  ", "#304878"),
            ("🤖 Robot movement", "#FF6040"),
        ]
        
        for text, color in flow_items:
            lbl = QLabel(text)
            lbl.setStyleSheet(f"color: {color}; font-size: 10px; letter-spacing: 1px;")
            hbox.addWidget(lbl)
        
        hbox.addStretch()
        
        version = QLabel("v1.0  ·  MLP  2→4→2")
        version.setStyleSheet("color: #202840; font-size: 9px;")
        hbox.addWidget(version)
        
        return footer
    
    def _wrap_panel(self, widget, title_text):
        """Envuelve un widget en un contenedor con título"""
        container = QFrame()
        container.setStyleSheet("""
            QFrame {
                background: rgba(16,22,40,200);
                border: 1px solid rgba(40,60,100,120);
                border-radius: 10px;
            }
        """)
        
        vbox = QVBoxLayout(container)
        vbox.setContentsMargins(4, 4, 4, 4)
        vbox.setSpacing(4)
        
        if title_text:
            lines = title_text.split('\n')
            lbl = QLabel(lines[0])
            lbl.setAlignment(Qt.AlignCenter)
            lbl.setStyleSheet("""
                color: #1E64FF;
                font-size: 11px;
                font-weight: bold;
                letter-spacing: 2px;
                padding: 6px;
                border-bottom: 1px solid rgba(30,100,255,80);
            """)
            vbox.addWidget(lbl)
            
            if len(lines) > 1:
                sub = QLabel(lines[1])
                sub.setAlignment(Qt.AlignCenter)
                sub.setStyleSheet("color: #304878; font-size: 9px; letter-spacing: 1px; padding-bottom: 2px;")
                vbox.addWidget(sub)
        
        vbox.addWidget(widget, 1)
        return container
    
    def _make_separator(self):
        """Crea un separador vertical decorativo"""
        sep = QFrame()
        sep.setFixedWidth(2)
        sep.setStyleSheet("""
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 rgba(0,80,160,0),
                stop:0.3 rgba(0,80,160,150),
                stop:0.7 rgba(0,80,160,150),
                stop:1 rgba(0,80,160,0));
        """)
        return sep
    
    def _on_emg_activated(self, side, level):
        """
        Callback cuando se activa una señal EMG.
        Procesa la señal a través de la red neuronal y actualiza las visualizaciones.
        """
        # Actualizar nivel EMG
        self.last_emg[side] = level
        
        # Propagación forward en la red neuronal
        emg_left  = self.last_emg['left']
        emg_right = self.last_emg['right']
        
        motor_out = self.nn.forward(emg_left, emg_right)
        activations = self.nn.get_all_activations()
        
        # Actualizar visualización de la red neuronal
        self.nn_viz.update_activations(activations)
        
        # Actualizar robot con las salidas de la red
        self.robot_viz.set_state(motor_out[0], motor_out[1])
        
        # Decaimiento: EMG decae con el tiempo
        # (se resetea gradualmente en _on_tick)
    
    def _on_tick(self):
        """
        Tick del timer principal (~30 FPS).
        Actualiza señales, animaciones y pulso neuronal.
        """
        # Actualizar señales EMG
        self.emg_panel.update_signals()
        
        # Actualizar nivel EMG en tiempo real
        left_level  = self.emg_panel.left_signal.get_current_level()
        right_level = self.emg_panel.right_signal.get_current_level()
        
        # Si hay señal activa, re-procesar por la red neuronal
        if left_level > 0.05 or right_level > 0.05:
            motor_out = self.nn.forward(left_level, right_level)
            activations = self.nn.get_all_activations()
            self.nn_viz.update_activations(activations)
            self.robot_viz.set_state(motor_out[0], motor_out[1])
        elif left_level < 0.01 and right_level < 0.01:
            # Sin señal: reset gradual
            zero_out = self.nn.forward(0.0, 0.0)
            self.robot_viz.set_state(zero_out[0], zero_out[1])
        
        # Animar el robot
        self.robot_viz.animate()
        
        # Animar pulso neuronal
        self.nn_viz.animate_pulse()


# =====================================================================
# PUNTO DE ENTRADA
# =====================================================================
def main():
    """Función principal - punto de entrada de la aplicación"""
    app = QApplication(sys.argv)
    app.setApplicationName("EMG Robot Controller")
    
    # Habilitar renderizado de alta DPI
    app.setAttribute(Qt.AA_UseHighDpiPixmaps, True)
    
    # Estilo global de la aplicación
    app.setStyle("Fusion")
    
    # Crear y mostrar ventana principal
    window = MainWindow()
    window.show()
    
    sys.exit(app.exec_())


if __name__ == "__main__":
    main()
