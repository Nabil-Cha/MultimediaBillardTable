import board
import neopixel
from paho.mqtt import client as mqtt
import json
import time
import threading

# ─────────────────────────────────────────────
#  LED SETUP
# ─────────────────────────────────────────────
pixel_pin = board.D18
num_pixels = 300
pixels = neopixel.NeoPixel(
    pixel_pin, num_pixels,
    auto_write=False,
    pixel_order=neopixel.RGB
)

# ─────────────────────────────────────────────
#  PLAYER COLORS — auto-assigned from pool
# ─────────────────────────────────────────────
COLOR_POOL = [
    (0, 0, 255),    # Blue
    (255, 0, 0),    # Red
    (0, 255, 0),    # Green
    (255, 165, 0),  # Orange
    (255, 0, 255),  # Pink
    (0, 255, 255),  # Cyan
]

PLAYER_COLORS = {}  # filled automatically as players appear
color_index = 0

# Group colors (once groups are assigned)
GROUP_COLORS = {
    "FULL":    (255, 165, 0),   # Orange  → solid balls
    "STRIPED": (128, 0, 128),   # Purple  → striped balls
    "NONE":    (255, 255, 255), # White   → no group yet
}

DEFAULT_COLOR = (255, 255, 255)  # White fallback

# Tracks each player's current group
player_groups = {}

# Currently active animation thread
animation_thread = None
stop_animation = threading.Event()


# ─────────────────────────────────────────────
#  HELPER — get color for a player
# ─────────────────────────────────────────────
def get_player_color(player):
    global color_index
    name  = player.get("name", "")
    group = player.get("group", "NONE")

    # Once group is assigned, use group color
    if group in ("FULL", "STRIPED"):
        return GROUP_COLORS[group]

    # Auto-assign a color if player is new
    if name not in PLAYER_COLORS:
        PLAYER_COLORS[name] = COLOR_POOL[color_index % len(COLOR_POOL)]
        color_index += 1
        print("New player '{}' assigned color {}".format(name, PLAYER_COLORS[name]))

    return PLAYER_COLORS[name]


# ─────────────────────────────────────────────
#  ANIMATION HELPERS
# ─────────────────────────────────────────────
def stop_current_animation():
    global animation_thread
    stop_animation.set()
    if animation_thread and animation_thread.is_alive():
        animation_thread.join(timeout=2)
    stop_animation.clear()


def run_animation(fn, *args):
    global animation_thread
    stop_current_animation()
    animation_thread = threading.Thread(target=fn, args=args, daemon=True)
    animation_thread.start()


def fill_solid(color):
    """Set all LEDs to one color (no thread needed)."""
    stop_current_animation()
    pixels.fill(color)
    pixels.show()


# ─────────────────────────────────────────────
#  ANIMATIONS
# ─────────────────────────────────────────────
def anim_turn_changed(color):
    """Wipe the strip in the player's color."""
    pixels.fill((0, 0, 0))
    pixels.show()
    for i in range(num_pixels):
        if stop_animation.is_set():
            return
        pixels[i] = color
        pixels.show()
        time.sleep(0.003)
    # Hold the color
    while not stop_animation.is_set():
        time.sleep(0.1)


def anim_ball_potted(color):
    """Quick white flash then hold player color."""
    for _ in range(3):
        if stop_animation.is_set():
            return
        pixels.fill((255, 255, 255))
        pixels.show()
        time.sleep(0.08)
        pixels.fill(color)
        pixels.show()
        time.sleep(0.08)
    while not stop_animation.is_set():
        time.sleep(0.1)


def anim_foul():
    """Red blink 5 times — something went wrong."""
    for _ in range(5):
        if stop_animation.is_set():
            return
        pixels.fill((255, 0, 0))
        pixels.show()
        time.sleep(0.15)
        pixels.fill((0, 0, 0))
        pixels.show()
        time.sleep(0.15)
    pixels.fill((0, 0, 0))
    pixels.show()


def anim_player_won():
    """Rainbow chase — celebration!"""
    def wheel(pos):
        if pos < 85:
            return (pos * 3, 255 - pos * 3, 0)
        elif pos < 170:
            pos -= 85
            return (255 - pos * 3, 0, pos * 3)
        else:
            pos -= 170
            return (0, pos * 3, 255 - pos * 3)

    for j in range(256 * 3):
        if stop_animation.is_set():
            return
        for i in range(num_pixels):
            pixels[i] = wheel((i + j) & 255)
        pixels.show()
        time.sleep(0.01)
    pixels.fill((0, 0, 0))
    pixels.show()


def anim_player_lost():
    """Slow fade to black — game over."""
    current = list(pixels)
    for step in range(50):
        if stop_animation.is_set():
            return
        factor = 1.0 - (step / 50.0)
        for i in range(num_pixels):
            r, g, b = current[i] if isinstance(current[i], tuple) else (0, 0, 0)
            pixels[i] = (int(r * factor), int(g * factor), int(b * factor))
        pixels.show()
        time.sleep(0.05)
    pixels.fill((0, 0, 0))
    pixels.show()


def anim_group_assigned(color):
    """Pulse the group color twice then hold."""
    for _ in range(2):
        for brightness in range(0, 255, 5):
            if stop_animation.is_set():
                return
            scaled = tuple(int(c * brightness / 255) for c in color)
            pixels.fill(scaled)
            pixels.show()
            time.sleep(0.01)
        for brightness in range(255, 0, -5):
            if stop_animation.is_set():
                return
            scaled = tuple(int(c * brightness / 255) for c in color)
            pixels.fill(scaled)
            pixels.show()
            time.sleep(0.01)
    # Hold the color after pulse
    pixels.fill(color)
    pixels.show()
    while not stop_animation.is_set():
        time.sleep(0.1)


# ─────────────────────────────────────────────
#  MQTT CALLBACKS
# ─────────────────────────────────────────────
def on_connect(client, userdata, flags, reason_code):
    print("Connected with result code {0}".format(reason_code))
    client.subscribe("game/lights")


def on_disconnect(client, userdata, rc):
    print("Disconnected from broker -> LEDs off")
    fill_solid((0, 0, 0))


def on_message(client, userdata, msg):
    print(msg.topic + " " + str(msg.payload))
    try:
        data = json.loads(msg.payload.decode("utf-8", "ignore"))

        # Ignore unsupported schema versions
        if data.get("schema", 1) != 1:
            print("Unsupported schema, ignoring.")
            return

        event_type = data.get("type", "")
        player     = data.get("player", {})

        # ── turn_changed ──────────────────────────
        if event_type == "turn_changed":
            color = get_player_color(player)
            print("Turn: {} -> {}".format(player.get("name"), color))
            run_animation(anim_turn_changed, color)

        # ── group_assigned ────────────────────────
        elif event_type == "group_assigned":
            group = player.get("group", "NONE")
            player_groups[player.get("name")] = group
            color = GROUP_COLORS.get(group, DEFAULT_COLOR)
            print("Group assigned: {} -> {} {}".format(player.get("name"), group, color))
            run_animation(anim_group_assigned, color)

        # ── ball_potted ───────────────────────────
        elif event_type == "ball_potted":
            ball  = data.get("ball", {})
            color = get_player_color(player)
            print("Ball potted: {} pocket {}".format(ball.get("color"), ball.get("pocket")))
            run_animation(anim_ball_potted, color)

        # ── foul ──────────────────────────────────
        elif event_type == "foul":
            foul_kind = data.get("foul", "")
            print("Foul: {} by {}".format(foul_kind, player.get("name")))
            run_animation(anim_foul)

        # ── player_won ────────────────────────────
        elif event_type == "player_won":
            print("Winner: {} score={}".format(player.get("name"), data.get("score")))
            run_animation(anim_player_won)

        # ── player_lost ───────────────────────────
        elif event_type == "player_lost":
            print("Lost: {} score={}".format(player.get("name"), data.get("score")))
            run_animation(anim_player_lost)

        # ── unknown event (ignore safely) ─────────
        else:
            print("Unknown event type '{}', ignoring.".format(event_type))

    except Exception as e:
        print("Error handling message: {}".format(e))


# ─────────────────────────────────────────────
#  MAIN
# ─────────────────────────────────────────────
pixels.fill((0, 0, 0))
pixels.show()

mqttc = mqtt.Client()
mqttc.on_connect    = on_connect
mqttc.on_disconnect = on_disconnect
mqttc.on_message    = on_message
mqttc.connect("192.168.137.1", 1883, 60)
mqttc.loop_forever()