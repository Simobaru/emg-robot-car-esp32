"""
╔══════════════════════════════════════════════════════════════════════════╗
║         NEUROCONTROL 2026 — Simulación Robot Diferencial                ║
║         Redes neuronales ENTRENADAS por gradiente descendente           ║
║                                                                          ║
║  Requisitos:  pip install pygame numpy                                   ║
║  Ejecutar:    python neurocontrol_sim.py                                 ║
╚══════════════════════════════════════════════════════════════════════════╝
"""

import pygame
import numpy as np
import math, random, sys, time
from collections import deque

# ══════════════════════════════════════════════════════════════
#  COLORES
# ══════════════════════════════════════════════════════════════
BG           = (15,  17,  26)
ROOM_BG      = (28,  33,  50)
ROOM_BORDER  = (60,  75, 110)
ROUGH_COLOR  = (80,  55,  30)
ROUGH_LINE   = (110, 80,  45)
TARGET_CLR   = (255, 200,  50)
ROBOT_CLR    = (50,  180, 255)
ROBOT_DIR    = (200, 240, 255)
PANEL_BORDER = (45,  55,  80)
ACT_LOW      = (30,  40,  80)
ACT_HIGH     = (80,  200, 255)
TEXT_MAIN    = (220, 230, 255)
TEXT_DIM     = (100, 115, 160)
TEXT_GOOD    = (80,  220, 140)
TEXT_WARN    = (255, 180,  50)
BLUE_ON      = (50,  180, 255)
ACT_FIRE     = (255, 120,  50)

# ══════════════════════════════════════════════════════════════
#  RED NEURONAL CON ENTRENAMIENTO POR BACKPROPAGATION
# ══════════════════════════════════════════════════════════════
class NN:
    """
    Red neuronal densa entrenada con backpropagation y SGD con momentum.
    Activación: tanh en capas ocultas, lineal en salida (para control)
                o sigmoid en salida (para clasificación).
    """
    def __init__(self, sizes, output_activation='linear', name="NN"):
        self.name       = name
        self.sizes      = sizes
        self.out_act    = output_activation
        self.activations= []   # para visualización

        rng = np.random.default_rng(0)
        self.W = []
        self.b = []
        self.vW= []   # momentum
        self.vb= []
        for i in range(len(sizes)-1):
            fan_in = sizes[i]
            scale  = np.sqrt(2.0 / fan_in)
            self.W.append(rng.normal(0, scale, (sizes[i+1], sizes[i])))
            self.b.append(np.zeros(sizes[i+1]))
            self.vW.append(np.zeros_like(self.W[-1]))
            self.vb.append(np.zeros_like(self.b[-1]))

    # ── Forward ──────────────────────────────────────
    def forward(self, x):
        x = np.array(x, dtype=float)
        self.activations = [x.copy()]
        for i, (w, b) in enumerate(zip(self.W, self.b)):
            z = w @ x + b
            if i < len(self.W) - 1:
                x = np.tanh(z)
            else:
                if self.out_act == 'sigmoid':
                    x = 1.0 / (1.0 + np.exp(-np.clip(z, -10, 10)))
                elif self.out_act == 'tanh':
                    x = np.tanh(z)
                else:   # linear
                    x = z
            self.activations.append(x.copy())
        return x

    def forward_with_grads(self, x):
        """Forward guardando pre-activaciones para backprop."""
        x    = np.array(x, dtype=float)
        zs   = []
        acts = [x.copy()]
        for i, (w, b) in enumerate(zip(self.W, self.b)):
            z = w @ acts[-1] + b
            zs.append(z)
            if i < len(self.W) - 1:
                a = np.tanh(z)
            else:
                if self.out_act == 'sigmoid':
                    a = 1.0 / (1.0 + np.exp(-np.clip(z, -10, 10)))
                elif self.out_act == 'tanh':
                    a = np.tanh(z)
                else:
                    a = z
            acts.append(a)
        return acts, zs

    # ── Backpropagation ───────────────────────────────
    def backward(self, acts, zs, y_true, lr=0.01, momentum=0.9, loss='mse'):
        y_pred = acts[-1]
        y_true = np.array(y_true, dtype=float)

        # Gradiente en la salida
        if loss == 'mse':
            delta = y_pred - y_true
        else:   # cross-entropy + sigmoid
            delta = y_pred - y_true

        # Derivada de activación de salida
        if self.out_act == 'sigmoid':
            delta *= y_pred * (1 - y_pred)
        elif self.out_act == 'tanh':
            delta *= (1 - y_pred**2)
        # linear: delta queda igual

        dW = []
        db = []
        for i in reversed(range(len(self.W))):
            dW.insert(0, np.outer(delta, acts[i]))
            db.insert(0, delta.copy())
            if i > 0:
                delta = self.W[i].T @ delta
                delta *= (1 - acts[i]**2)   # derivada tanh

        # SGD con momentum
        for i in range(len(self.W)):
            self.vW[i] = momentum * self.vW[i] - lr * dW[i]
            self.vb[i] = momentum * self.vb[i] - lr * db[i]
            self.W[i] += self.vW[i]
            self.b[i]  += self.vb[i]

    def train_step(self, x, y, lr=0.01, momentum=0.9, loss='mse'):
        acts, zs = self.forward_with_grads(x)
        self.backward(acts, zs, y, lr, momentum, loss)
        return float(np.mean((acts[-1] - np.array(y))**2))

    def get_activations(self):
        return [np.clip(np.abs(a), 0, 1) for a in self.activations]

    def layer_sizes(self):
        return self.sizes


# ══════════════════════════════════════════════════════════════
#  ENTRENAMIENTO DE LAS REDES
# ══════════════════════════════════════════════════════════════

def train_terrain_nn(epochs=3000):
    """
    P1 — Clasificador de terreno.
    Entrada: [imu_val, imu_var]   (0..1)
    Salida:  [prob_plano, prob_irregular]  (sigmoid)

    Datos sintéticos:
    - Terreno plano:     imu ∈ [0.00, 0.15],  var pequeña
    - Terreno irregular: imu ∈ [0.60, 1.00],  var grande
    """
    nn  = NN([2, 6, 4, 2], output_activation='sigmoid', name="Terrain Classifier")
    rng = np.random.default_rng(42)

    for _ in range(epochs):
        if rng.random() < 0.5:   # plano
            imu = rng.uniform(0.00, 0.15)
            var = rng.uniform(0.00, 0.05)
            y   = [1.0, 0.0]
        else:                     # irregular
            imu = rng.uniform(0.60, 1.00)
            var = rng.uniform(0.15, 0.60)
            y   = [0.0, 1.0]
        nn.train_step([imu, var], y, lr=0.05)

    return nn


def train_motor_nn(epochs=8000):
    """
    P2 — Control neuromotor.
    Entrada: [angulo_norm (-1..1), dist_norm (0..1)]
    Salida:  [vL_norm, vR_norm]  ∈ (-1..1)  tanh

    La ley de control que debe aprender:
      Si ángulo > 0 (objetivo a la derecha): vR > vL
      Si ángulo < 0 (objetivo a la izquierda): vL > vR
      Velocidad base ∝ dist_norm
      Cuando dist_norm → 0: vL,vR → 0
    """
    nn  = NN([2, 8, 6, 2], output_activation='tanh', name="Neuromotor Controller")
    rng = np.random.default_rng(7)

    for _ in range(epochs):
        ang  = rng.uniform(-1.0, 1.0)   # ángulo relativo normalizado
        dist = rng.uniform(0.0,  1.0)   # distancia normalizada

        # Ley de control objetivo (lo que la red debe aprender)
        base = dist * 0.9                        # velocidad proporcional a distancia
        steer= ang  * 0.7                        # diferencial de giro
        vL   = np.clip( base - steer, -1, 1)
        vR   = np.clip( base + steer, -1, 1)

        # Zona muerta cerca del objetivo
        if dist < 0.10:
            vL = vR = 0.0

        nn.train_step([ang, dist], [vL, vR], lr=0.02)

    return nn


def train_arbiter_nn(boldness=0.5, epochs=4000):
    """
    P3 — Árbitro con memoria.
    Entrada: [irregular(0/1), dist_norm, ang_01, memoria(0..1)]
    Salida:  [w_atraccion, w_evasion]  ∈ (0..1)  sigmoid

    Con boldness=1 (temerario):  w_atraccion > w_evasion siempre
    Con boldness=0 (cauteloso):  w_evasion   > w_atraccion cuando hay terreno rugoso
    Con boldness=0.5 (neutro):   equilibrio basado en distancia y memoria
    """
    nn  = NN([4, 8, 6, 2], output_activation='sigmoid', name="Arbiter + Memory")
    rng = np.random.default_rng(13)
    b   = float(boldness)

    for _ in range(epochs):
        irreg  = float(rng.random() < 0.45)
        dist   = rng.uniform(0, 1)
        ang    = rng.uniform(0, 1)
        mem    = rng.uniform(0, 1)

        # Comportamiento deseado del árbitro según boldness
        if irreg or mem > 0.5:
            # Hay terreno peligroso
            w_attr = b                  # temerario → sigue yendo
            w_evad = 1.0 - b            # cauteloso → evade
        else:
            # Terreno seguro: siempre ir al objetivo
            w_attr = 0.85
            w_evad = 0.15

        # Normalizar para que sumen ~1
        total  = w_attr + w_evad + 1e-6
        w_attr /= total
        w_evad /= total

        nn.train_step([irreg, dist, ang, mem], [w_attr, w_evad], lr=0.03)

    return nn


# ══════════════════════════════════════════════════════════════
#  ROBOT DIFERENCIAL
# ══════════════════════════════════════════════════════════════
class DifferentialRobot:
    RADIUS     = 16
    WHEEL_BASE = 28.0
    MAX_SPEED  = 2.4
    STOP_DIST  = 52   # píxeles ≈ 5 cm en escala

    def __init__(self, x, y, angle=0.0):
        self.x     = float(x)
        self.y     = float(y)
        self.angle = float(angle)
        self.vl    = 0.0
        self.vr    = 0.0
        self.trail = deque(maxlen=400)
        self.state = "idle"

    def update(self, vl, vr, room):
        self.vl = float(np.clip(vl, -self.MAX_SPEED, self.MAX_SPEED))
        self.vr = float(np.clip(vr, -self.MAX_SPEED, self.MAX_SPEED))
        v     = (self.vl + self.vr) / 2.0
        omega = (self.vr - self.vl) / self.WHEEL_BASE
        nx    = self.x + v * math.cos(self.angle)
        ny    = self.y + v * math.sin(self.angle)
        self.angle = (self.angle + omega) % (2 * math.pi)
        m = self.RADIUS + 6
        self.x = float(np.clip(nx, room.left+m,  room.right-m))
        self.y = float(np.clip(ny, room.top+m,   room.bottom-m))
        self.trail.append((int(self.x), int(self.y)))

    def get_imu(self, rough_zones):
        on_rough = any(z["rect"].collidepoint(self.x, self.y) for z in rough_zones)
        val = (0.75 + abs(random.gauss(0, 0.18))) if on_rough \
              else (0.04 + abs(random.gauss(0, 0.025)))
        return float(np.clip(val, 0, 1)), on_rough

    def dist_to(self, tx, ty):
        return math.hypot(tx - self.x, ty - self.y)

    def angle_to(self, tx, ty):
        ta   = math.atan2(ty - self.y, tx - self.x)
        diff = ta - self.angle
        while diff >  math.pi: diff -= 2*math.pi
        while diff < -math.pi: diff += 2*math.pi
        return diff / math.pi   # -1..1


# ══════════════════════════════════════════════════════════════
#  PANTALLA DE CARGA
# ══════════════════════════════════════════════════════════════
def show_loading(screen, fonts, msg, pct):
    W, H = screen.get_size()
    screen.fill(BG)
    t1 = fonts[0].render("NEUROCONTROL 2026", True, BLUE_ON)
    t2 = fonts[1].render("Entrenando redes neuronales…", True, TEXT_DIM)
    t3 = fonts[1].render(msg, True, TEXT_GOOD)
    screen.blit(t1, (W//2 - t1.get_width()//2, H//2 - 80))
    screen.blit(t2, (W//2 - t2.get_width()//2, H//2 - 40))
    screen.blit(t3, (W//2 - t3.get_width()//2, H//2 - 10))
    bar_w = 400
    bar_h = 18
    bx    = W//2 - bar_w//2
    by    = H//2 + 30
    pygame.draw.rect(screen, (30, 35, 55), (bx, by, bar_w, bar_h), border_radius=9)
    pygame.draw.rect(screen, BLUE_ON,
                     (bx, by, int(bar_w * pct), bar_h), border_radius=9)
    pygame.draw.rect(screen, PANEL_BORDER, (bx, by, bar_w, bar_h), 1, border_radius=9)
    pct_t = fonts[1].render(f"{int(pct*100)}%", True, TEXT_MAIN)
    screen.blit(pct_t, (W//2 - pct_t.get_width()//2, by + bar_h + 8))
    pygame.display.flip()


# ══════════════════════════════════════════════════════════════
#  SIMULACIÓN
# ══════════════════════════════════════════════════════════════
class NeurocontrolSim:
    WIN_W = 1300
    WIN_H = 760
    RX, RY, RW, RH = 20, 20, 650, 540
    PX, PW = 685, 605
    FPS = 60

    def __init__(self, terrain_nn, motor_nn, arbiter_nn_fn):
        pygame.init()
        pygame.display.set_caption("Neurocontrol 2026 — Robot Diferencial")
        self.screen = pygame.display.set_mode((self.WIN_W, self.WIN_H))
        self.clock  = pygame.time.Clock()

        self.fB = pygame.font.SysFont("Consolas", 19, bold=True)
        self.fT = pygame.font.SysFont("Consolas", 13, bold=True)
        self.fL = pygame.font.SysFont("Consolas", 12)
        self.fS = pygame.font.SysFont("Consolas", 10)

        self.room_rect = pygame.Rect(self.RX, self.RY, self.RW, self.RH)

        self.rough_zones = [
            {"rect": pygame.Rect(160,  70, 170, 130), "label": "Zona A"},
            {"rect": pygame.Rect(390, 280, 150, 140), "label": "Zona B"},
            {"rect": pygame.Rect( 90, 330, 110, 100), "label": "Zona C"},
        ]

        self.terrain_nn   = terrain_nn
        self.motor_nn     = motor_nn
        self.arbiter_nn_fn= arbiter_nn_fn   # función para reconstruir con boldness
        self.boldness     = 0.5
        self.arbiter_nn   = arbiter_nn_fn(self.boldness)

        self.robot  = DifferentialRobot(100, 450, angle=-0.2)
        self.target = [480.0, 140.0]

        self.running      = False
        self.mode         = 1
        self.memory_state = 0.0
        self.imu_history  = deque(maxlen=120)
        self.dist_history = deque(maxlen=120)
        self.log_entries  = deque(maxlen=14)
        self.frame        = 0
        self.terrain_lbl  = "Plano ✓"
        self.behavior_lbl = "Idle"
        self.dragging_tgt = False
        self.sliding      = False

        self.t_acts = []
        self.m_acts = []
        self.a_acts = []

        # UI rects (se asignan en draw)
        self.btn_play    = pygame.Rect(0,0,1,1)
        self.btn_reset   = pygame.Rect(0,0,1,1)
        self.mode_rects  = []
        self.slider_rect = pygame.Rect(0,0,1,1)
        self.slider_track= pygame.Rect(0,0,1,1)

        self.add_log("Redes entrenadas. SPACE para iniciar.", TEXT_GOOD)
        self.add_log("Arrastra el objetivo dorado con el mouse.", TEXT_DIM)
        self.add_log("1=Aproximación  2=Evasión  3=Árbitro", TEXT_DIM)

    # ── Lógica neuronal ────────────────────────────────────────
    def neural_step(self):
        r      = self.robot
        tx, ty = self.target
        MAX    = r.MAX_SPEED

        # Sensores
        imu_val, on_rough = r.get_imu(self.rough_zones)
        dist_px           = r.dist_to(tx, ty)
        ang_norm          = r.angle_to(tx, ty)          # -1..1
        dist_norm         = min(dist_px / 500.0, 1.0)   #  0..1

        self.imu_history.append(imu_val)
        self.dist_history.append(dist_px)

        recent  = list(self.imu_history)[-15:]
        imu_var = float(np.clip(np.var(recent) * 25.0, 0, 1)) \
                  if len(recent) > 3 else 0.0

        # ── P1: Clasificador de terreno ──────────────────────
        t_raw = self.terrain_nn.forward([imu_val, imu_var])
        self.t_acts = self.terrain_nn.get_activations()
        # Suavizar con softmax para probabilidades limpias
        t_exp = np.exp(t_raw - t_raw.max())
        t_out = t_exp / t_exp.sum()
        terrain_irregular = bool(t_out[1] > t_out[0])
        self.terrain_lbl  = "IRREGULAR ⚠" if terrain_irregular else "Plano ✓"
        evade_cert        = float(t_out[1])             # 0..1

        # ── P2: Control neuromotor ───────────────────────────
        m_out = self.motor_nn.forward([ang_norm, dist_norm])
        self.m_acts = self.motor_nn.get_activations()
        # Salida en (-1..1), escalar a MAX_SPEED
        vl_approach = float(m_out[0]) * MAX
        vr_approach = float(m_out[1]) * MAX

        # Zona de parada: apagar motores
        if dist_px < r.STOP_DIST:
            vl_approach = vr_approach = 0.0
            r.state = "stopped"
        elif dist_px < r.STOP_DIST * 1.8:
            # Frenar suavemente
            scale = (dist_px - r.STOP_DIST) / (r.STOP_DIST * 0.8)
            vl_approach *= scale
            vr_approach *= scale

        # ── Evasión de terreno (sale de la certeza de P1) ────
        vl_evade =  MAX * evade_cert   # giro: izq adelante
        vr_evade = -MAX * evade_cert   # giro: der atrás

        # ── P3: Árbitro con memoria ───────────────────────────
        self.memory_state = float(np.clip(
            0.88 * self.memory_state + 0.12 * float(terrain_irregular), 0, 1))
        ang_01 = ang_norm * 0.5 + 0.5   # remapear a 0..1 para la red
        a_out  = self.arbiter_nn.forward(
            [float(terrain_irregular), dist_norm, ang_01, self.memory_state])
        self.a_acts = self.arbiter_nn.get_activations()
        w_attr = float(np.clip(a_out[0], 0, 1))
        w_evad = float(np.clip(a_out[1], 0, 1))
        total  = w_attr + w_evad + 1e-6

        # ── Selección por modo ───────────────────────────────
        if self.mode == 1:
            # Solo aproximación neuromotora
            vl, vr = vl_approach, vr_approach
            if dist_px > r.STOP_DIST:
                r.state = "navigating"
            self.behavior_lbl = "Aproximación Neuromotora"

        elif self.mode == 2:
            # Solo evasión
            if terrain_irregular:
                vl, vr = vl_evade, vr_evade
                r.state = "avoiding"
                self.behavior_lbl = f"Evasión  (cert={evade_cert:.2f})"
            else:
                # Avanza recto si el terreno es plano
                vl = vr = MAX * 0.65
                r.state = "navigating"
                self.behavior_lbl = "Avanzando (terreno plano)"

        else:
            # Árbitro: combinación ponderada
            if dist_px < r.STOP_DIST:
                vl = vr = 0.0
                r.state = "stopped"
                self.behavior_lbl = "Detenido en objetivo ✓"
            else:
                vl = (w_attr * vl_approach + w_evad * vl_evade) / total
                vr = (w_attr * vr_approach + w_evad * vr_evade) / total
                if terrain_irregular and w_evad > w_attr:
                    r.state = "avoiding"
                    self.behavior_lbl = (f"Árbitro → Evasión  "
                                         f"[e={w_evad:.2f} a={w_attr:.2f}]")
                else:
                    r.state = "navigating"
                    self.behavior_lbl = (f"Árbitro → Atracción  "
                                         f"[a={w_attr:.2f} e={w_evad:.2f}]")

        r.update(vl, vr, self.room_rect)

        # Log periódico
        if self.frame % 90 == 0:
            self.add_log(
                f"Dist={dist_px:.0f}px  IMU={imu_val:.2f}  "
                f"Ang={ang_norm:.2f}  {'RUGOSO' if terrain_irregular else 'plano'}",
                TEXT_DIM)
        if terrain_irregular and self.frame % 45 == 0:
            self.add_log(f"⚠ Terreno irregular  cert={evade_cert:.2f}", TEXT_WARN)
        if r.state == "stopped" and self.frame % 120 == 0:
            self.add_log(f"✓ Objetivo alcanzado a {dist_px:.0f}px", TEXT_GOOD)

    def add_log(self, msg, color=TEXT_DIM):
        self.log_entries.appendleft({"msg": msg, "color": color, "t": time.time()})

    # ── Dibujo — sala ──────────────────────────────────────────
    def draw_room(self):
        s = self.screen
        pygame.draw.rect(s, ROOM_BG, self.room_rect)

        # Zonas rugosas
        for zone in self.rough_zones:
            r2 = zone["rect"]
            pygame.draw.rect(s, ROUGH_COLOR, r2)
            for i in range(r2.left, r2.right + 14, 14):
                x1 = max(i, r2.left);  x2 = max(i-16, r2.left)
                pygame.draw.line(s, ROUGH_LINE, (x1, r2.top), (x2, r2.bottom), 1)
            lbl = self.fS.render(zone["label"], True, (180, 140, 80))
            s.blit(lbl, (r2.x+4, r2.y+4))

        # Trail
        pts = list(self.robot.trail)
        if len(pts) > 2:
            n = len(pts)
            for i in range(1, n):
                t = i / n
                col = (int(30+100*t), int(80+100*t), int(170+60*t))
                pygame.draw.line(s, col, pts[i-1], pts[i], 2)

        # Objetivo (radio de parada en punteado)
        tx, ty = int(self.target[0]), int(self.target[1])
        pygame.draw.circle(s, (50, 35, 5), (tx+3, ty+3), 15)
        pygame.draw.circle(s, TARGET_CLR, (tx, ty), 15)
        pygame.draw.circle(s, (255, 255, 200), (tx, ty), 15, 2)
        pygame.draw.circle(s, (200, 160, 40), (tx, ty), self.robot.STOP_DIST, 1)
        s.blit(self.fS.render("OBJETIVO", True, TARGET_CLR), (tx-24, ty+18))

        # Robot
        rx, ry = int(self.robot.x), int(self.robot.y)
        sc = {"idle": ROBOT_CLR, "navigating": TEXT_GOOD,
              "avoiding": TEXT_WARN, "stopped": (50, 255, 150)}
        rc = sc.get(self.robot.state, ROBOT_CLR)
        pygame.draw.circle(s, (10,15,30), (rx+3, ry+3), self.robot.RADIUS)
        pygame.draw.circle(s, rc, (rx, ry), self.robot.RADIUS)
        pygame.draw.circle(s, (200, 230, 255), (rx, ry), self.robot.RADIUS, 2)
        dx = int(math.cos(self.robot.angle)*(self.robot.RADIUS+7))
        dy = int(math.sin(self.robot.angle)*(self.robot.RADIUS+7))
        pygame.draw.line(s, ROBOT_DIR, (rx, ry), (rx+dx, ry+dy), 3)

        pygame.draw.rect(s, ROOM_BORDER, self.room_rect, 2)

        # Info bajo la sala
        dist_now = self.robot.dist_to(*self.target)
        rc2 = {"idle": TEXT_DIM, "navigating": TEXT_GOOD,
               "avoiding": TEXT_WARN, "stopped": (50,255,150)
               }.get(self.robot.state, TEXT_DIM)
        s.blit(self.fL.render(
            f"Estado: {self.robot.state.upper()}   "
            f"Dist: {dist_now:.0f}px   Terreno: {self.terrain_lbl}",
            True, rc2), (self.RX, self.RY+self.RH+6))
        s.blit(self.fL.render(
            f"Comportamiento: {self.behavior_lbl}", True, TEXT_DIM),
            (self.RX, self.RY+self.RH+22))

    # ── Dibujo — panel ─────────────────────────────────────────
    def draw_panel(self):
        s = self.screen
        px, pw = self.PX, self.PW
        py = 10

        s.blit(self.fB.render("NEUROCONTROL 2026", True, BLUE_ON), (px, py)); py += 26
        s.blit(self.fL.render("Simulación — Robot Diferencial", True, TEXT_DIM),
               (px, py)); py += 20
        pygame.draw.line(s, PANEL_BORDER, (px,py),(px+pw,py),1); py += 8

        py = self._draw_controls(px, py, pw)
        pygame.draw.line(s, PANEL_BORDER, (px,py),(px+pw,py),1); py += 8

        py = self._draw_nn("P1 — Clasificador de Terreno",
            self.t_acts, self.terrain_nn.layer_sizes(),
            self.terrain_lbl,
            [(255,180,60),(255,80,40)], px, py, pw); py += 4
        py = self._draw_nn("P2 — Control Neuromotor",
            self.m_acts, self.motor_nn.layer_sizes(),
            f"vL={self.robot.vl:.2f}  vR={self.robot.vr:.2f}",
            [(80,220,140),(50,200,120)], px, py, pw); py += 4
        py = self._draw_nn("P3 — Árbitro + Memoria",
            self.a_acts, self.arbiter_nn.layer_sizes(),
            self.behavior_lbl,
            [(180,80,255),(80,150,255)], px, py, pw)

        pygame.draw.line(s, PANEL_BORDER, (px,py),(px+pw,py),1); py += 8
        py = self._draw_signals(px, py, pw)
        pygame.draw.line(s, PANEL_BORDER, (px,py),(px+pw,py),1); py += 8
        self._draw_log(px, py, pw)

    def _draw_controls(self, px, py, pw):
        s = self.screen
        s.blit(self.fT.render("▶ CONTROLES", True, TEXT_MAIN), (px,py)); py += 20

        # Play / Pause
        bw, bh = 110, 27
        self.btn_play = pygame.Rect(px, py, bw, bh)
        c1 = (20,90,40) if not self.running else (90,25,25)
        c2 = (60,200,90) if not self.running else (200,60,60)
        pygame.draw.rect(s, c1, self.btn_play, border_radius=5)
        pygame.draw.rect(s, c2, self.btn_play, 1, border_radius=5)
        s.blit(self.fL.render("▶ PLAY" if not self.running else "⏸ PAUSA",
               True, TEXT_MAIN), (self.btn_play.x+16, self.btn_play.y+6))

        # Reset
        self.btn_reset = pygame.Rect(px+bw+8, py, 80, bh)
        pygame.draw.rect(s, (35,35,60), self.btn_reset, border_radius=5)
        pygame.draw.rect(s, PANEL_BORDER, self.btn_reset, 1, border_radius=5)
        s.blit(self.fL.render("↺ RESET", True, TEXT_DIM),
               (self.btn_reset.x+8, self.btn_reset.y+6))
        py += bh + 10

        # Botones de modo
        mw = (pw - 8) // 3
        self.mode_rects = []
        mlabels = ["1 — Aproximación", "2 — Evasión", "3 — Árbitro"]
        for i, ml in enumerate(mlabels):
            r = pygame.Rect(px+i*(mw+4), py, mw, 27)
            self.mode_rects.append(r)
            active = (self.mode == i+1)
            pygame.draw.rect(s, (20,55,110) if active else (25,28,45),
                             r, border_radius=4)
            pygame.draw.rect(s, BLUE_ON if active else PANEL_BORDER,
                             r, 1, border_radius=4)
            s.blit(self.fS.render(ml, True, TEXT_MAIN if active else TEXT_DIM),
                   (r.x+5, r.y+8))
        py += 33

        # Slider boldness
        dim = (self.mode != 3)
        s.blit(self.fS.render(
            f"Temeridad: {self.boldness:.2f}   "
            f"{'[solo activo en modo 3]' if dim else '[cauteloso ←——→ temerario]'}",
            True, TEXT_DIM if dim else TEXT_MAIN), (px, py)); py += 15

        track = pygame.Rect(px, py, pw-4, 11)
        self.slider_track = track
        self.slider_rect  = pygame.Rect(px-5, py-8, pw+10, 28)
        pygame.draw.rect(s, (25,30,50), track, border_radius=5)
        if not dim:
            fw  = int((pw-4)*self.boldness)
            rc_ = int(60+195*self.boldness)
            gc_ = int(180-100*self.boldness)
            bc_ = int(255-195*self.boldness)
            pygame.draw.rect(s, (rc_,gc_,bc_),
                             pygame.Rect(px,py,fw,11), border_radius=5)
            kx  = px+fw
            pygame.draw.circle(s, (230,235,255),(kx,py+5),8)
            pygame.draw.circle(s, (150,160,200),(kx,py+5),8,1)
        else:
            pygame.draw.rect(s, (38,42,65), track, border_radius=5)
        py += 22
        return py

    def _draw_nn(self, title, activations, layer_sizes, status, out_colors,
                 px, py, pw):
        s = self.screen
        hdr = pygame.Rect(px-2, py-1, pw+4, 17)
        pygame.draw.rect(s, (26,33,54), hdr, border_radius=3)
        s.blit(self.fT.render(title, True, (150,190,255)), (px+2,py)); py += 19

        if not activations:
            s.blit(self.fS.render("(sin activación — presiona PLAY)", True, TEXT_DIM),
                   (px+4, py))
            return py + 14

        nl   = len(layer_sizes)
        lw   = max(32, (pw-8)//nl)
        maxn = max(layer_sizes)
        ch   = max(8, min(16, 76//maxn))
        ph   = maxn*(ch+3) + 18

        for li, (n, acts) in enumerate(zip(layer_sizes, activations)):
            lx = px + li*lw + 2
            s.blit(self.fS.render(f"L{li}", True, TEXT_DIM), (lx, py))
            for ni in range(min(n, len(acts))):
                val = float(np.clip(acts[ni], 0, 1))
                ny  = py + 14 + ni*(ch+3)
                lo  = np.array(ACT_LOW)
                hi  = np.array(out_colors[ni%2] if li==nl-1 else ACT_HIGH)
                col = tuple((lo + val*(hi-lo)).astype(int))
                cell = pygame.Rect(lx, ny, lw-6, ch)
                pygame.draw.rect(s, col, cell, border_radius=2)
                if ch >= 11:
                    vt = self.fS.render(f"{val:.2f}", True,
                        (230,240,255) if val>0.45 else (80,90,130))
                    s.blit(vt, (lx+2, ny+1))
            if li < nl-1:
                nlx = px+(li+1)*lw+2
                nn2 = layer_sizes[li+1]
                for ni in range(min(n, 5)):
                    y1 = py+14+ni*(ch+3)+ch//2
                    for nj in range(min(nn2, 5)):
                        y2 = py+14+nj*(ch+3)+ch//2
                        pygame.draw.line(s,(32,40,62),(lx+lw-6,y1),(nlx,y2),1)

        py += ph
        s.blit(self.fS.render(f"→ {status}", True, TEXT_GOOD), (px+4,py))
        py += 14
        return py

    def _draw_signals(self, px, py, pw):
        s = self.screen
        s.blit(self.fT.render("▶ SEÑALES EN TIEMPO REAL", True, TEXT_MAIN),
               (px,py)); py += 18
        graphs = [
            ("IMU (vibración)",  self.imu_history,  (255,160,50),  1.0),
            ("Distancia (px)",   self.dist_history, (80, 200,255), 500.0),
        ]
        for label, data, color, maxv in graphs:
            gh = 42
            gr = pygame.Rect(px, py, pw-4, gh)
            pygame.draw.rect(s, (18,22,38), gr, border_radius=3)
            pygame.draw.rect(s, PANEL_BORDER, gr, 1, border_radius=3)
            s.blit(self.fS.render(label, True, color), (px+4, py+2))
            pts = list(data)
            if len(pts) > 2:
                step = (pw-12)/len(pts)
                prev = None
                for i, v in enumerate(pts):
                    nx2 = int(px+6+i*step)
                    ny2 = int(py+gh-5-(v/maxv)*(gh-14))
                    ny2 = max(py+4, min(py+gh-4, ny2))
                    if prev:
                        pygame.draw.line(s, color, prev, (nx2,ny2), 1)
                    prev = (nx2, ny2)
            if pts:
                s.blit(self.fS.render(f"{pts[-1]:.2f}", True, color),
                       (px+pw-46, py+2))
            py += gh+5

        # Barra memoria
        mr = pygame.Rect(px, py, pw-4, 14)
        pygame.draw.rect(s, (18,22,38), mr, border_radius=3)
        mw2 = int((pw-4)*np.clip(self.memory_state,0,1))
        pygame.draw.rect(s, (160,70,240),
                         pygame.Rect(px,py,mw2,14), border_radius=3)
        s.blit(self.fS.render(f"Memoria árbitro: {self.memory_state:.3f}",
               True, TEXT_MAIN), (px+4,py+2))
        py += 20
        return py

    def _draw_log(self, px, py, pw):
        s = self.screen
        s.blit(self.fT.render("▶ LOG DEL SISTEMA", True, TEXT_MAIN), (px,py))
        py += 18
        for entry in list(self.log_entries)[:10]:
            age = time.time() - entry["t"]
            f   = max(0.3, 1.0 - age/25.0)
            col = tuple(int(c*f) for c in entry["color"])
            s.blit(self.fS.render(f"› {entry['msg']}", True, col), (px+4,py))
            py += 13

    def draw_hud(self):
        s   = self.screen
        fps = self.clock.get_fps()
        s.blit(self.fS.render(f"FPS:{fps:.0f}", True, TEXT_DIM),
               (self.WIN_W-60, self.WIN_H-16))
        s.blit(self.fS.render(
            "SPACE=Play/Pausa   R=Reset   1/2/3=Modo   Arrastra objetivo con mouse",
            True, TEXT_DIM), (self.RX, self.WIN_H-16))

    # ── Eventos ────────────────────────────────────────────────
    def handle_events(self):
        for event in pygame.event.get():
            if event.type == pygame.QUIT:
                return False

            if event.type == pygame.KEYDOWN:
                k = event.key
                if k == pygame.K_SPACE:
                    self.running = not self.running
                    self.add_log("▶ Iniciada." if self.running else "⏸ Pausada.",
                                 TEXT_GOOD)
                elif k == pygame.K_r:
                    self._reset()
                elif k in (pygame.K_1, pygame.K_KP1):
                    self.mode = 1; self.add_log("Modo 1: Aproximación", BLUE_ON)
                elif k in (pygame.K_2, pygame.K_KP2):
                    self.mode = 2; self.add_log("Modo 2: Evasión", TEXT_WARN)
                elif k in (pygame.K_3, pygame.K_KP3):
                    self.mode = 3; self.add_log("Modo 3: Árbitro", ACT_FIRE)

            if event.type == pygame.MOUSEBUTTONDOWN and event.button == 1:
                mx, my = event.pos
                if self.btn_play.collidepoint(mx, my):
                    self.running = not self.running
                    self.add_log("▶ Iniciada." if self.running else "⏸ Pausada.",
                                 TEXT_GOOD)
                elif self.btn_reset.collidepoint(mx, my):
                    self._reset()
                else:
                    for i, r in enumerate(self.mode_rects):
                        if r.collidepoint(mx, my):
                            self.mode = i+1
                            self.add_log(
                                ["Modo 1: Aproximación",
                                 "Modo 2: Evasión",
                                 "Modo 3: Árbitro"][i],
                                BLUE_ON)
                    # Slider
                    if self.mode == 3 and self.slider_rect.collidepoint(mx,my):
                        self.sliding = True
                        self._update_boldness(mx)
                    # Arrastrar objetivo
                    tx2, ty2 = int(self.target[0]), int(self.target[1])
                    if math.hypot(mx-tx2, my-ty2) < 24:
                        self.dragging_tgt = True

            if event.type == pygame.MOUSEBUTTONUP and event.button == 1:
                self.sliding = False
                self.dragging_tgt = False

            if event.type == pygame.MOUSEMOTION:
                mx, my = event.pos
                if self.sliding and self.mode == 3:
                    self._update_boldness(mx)
                if self.dragging_tgt:
                    m = self.robot.RADIUS + 5
                    self.target[0] = float(np.clip(
                        mx, self.room_rect.left+m, self.room_rect.right-m))
                    self.target[1] = float(np.clip(
                        my, self.room_rect.top+m,  self.room_rect.bottom-m))

        return True

    def _update_boldness(self, mouse_x):
        tr = self.slider_track
        self.boldness = float(np.clip((mouse_x-tr.x)/max(tr.width,1), 0, 1))
        self.arbiter_nn = self.arbiter_nn_fn(self.boldness)
        tag = ("temerario" if self.boldness > 0.65
               else "cauteloso" if self.boldness < 0.35 else "equilibrado")
        self.add_log(f"Temeridad={self.boldness:.2f}  ({tag})", ACT_FIRE)

    def _reset(self):
        self.robot         = DifferentialRobot(100, 450, angle=-0.2)
        self.memory_state  = 0.0
        self.running       = False
        self.imu_history.clear()
        self.dist_history.clear()
        self.t_acts = self.m_acts = self.a_acts = []
        self.behavior_lbl = "Idle"
        self.terrain_lbl  = "Plano ✓"
        self.add_log("↺ Sistema reiniciado.", TEXT_WARN)

    # ── Bucle principal ────────────────────────────────────────
    def run(self):
        going = True
        while going:
            going = self.handle_events()
            self.screen.fill(BG)
            if self.running:
                self.neural_step()
                self.frame += 1
            self.draw_room()
            self.draw_panel()
            self.draw_hud()
            pygame.display.flip()
            self.clock.tick(self.FPS)
        pygame.quit()
        sys.exit()


# ══════════════════════════════════════════════════════════════
#  PUNTO DE ENTRADA
# ══════════════════════════════════════════════════════════════
if __name__ == "__main__":
    pygame.init()
    screen = pygame.display.set_mode((1300, 760))
    pygame.display.set_caption("Neurocontrol 2026 — Entrenando…")
    fB = pygame.font.SysFont("Consolas", 22, bold=True)
    fL = pygame.font.SysFont("Consolas", 13)
    fonts = [fB, fL]

    # Procesar eventos mínimos para que la ventana no se congele
    def pump(): pygame.event.pump()

    show_loading(screen, fonts, "Entrenando P1: Clasificador de Terreno…", 0.05)
    pump()
    terrain_nn = train_terrain_nn(epochs=3000)

    show_loading(screen, fonts, "Entrenando P2: Control Neuromotor…", 0.40)
    pump()
    motor_nn = train_motor_nn(epochs=8000)

    show_loading(screen, fonts, "Entrenando P3: Árbitro con Memoria…", 0.80)
    pump()
    # Entrenamos con boldness=0.5 de base; se reentrena al mover el slider
    base_arbiter = train_arbiter_nn(boldness=0.5, epochs=4000)

    show_loading(screen, fonts, "¡Listo! Iniciando simulación…", 1.0)
    pump()
    pygame.time.wait(600)

    # La función del árbitro reentrena con la boldness actual
    def arbiter_fn(boldness):
        return train_arbiter_nn(boldness=boldness, epochs=2000)

    sim = NeurocontrolSim(terrain_nn, motor_nn, arbiter_fn)
    sim.run()