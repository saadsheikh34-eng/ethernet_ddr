import cv2
import socket
import time
import sys

# =========================
# CONFIGURATION
# =========================
BOARD_IP = "192.168.1.10"      # FPGA IP
BOARD_PORT = 6001

WIDTH = 640
HEIGHT = 480
FPS = 30

# =========================
# MAIN
# =========================
def main():

    # ---------- VIDEO PATH ----------
    video_path = r"C:\Users\Saad\Desktop\echoes\video\test_video_640x480.mp4"

    # Use video file
    cap = cv2.VideoCapture(video_path)

    if not cap.isOpened():
        print("ERROR: Could not open video file")
        return

    # Set resolution
    cap.set(cv2.CAP_PROP_FRAME_WIDTH, WIDTH)
    cap.set(cv2.CAP_PROP_FRAME_HEIGHT, HEIGHT)
    cap.set(cv2.CAP_PROP_FPS, FPS)

    # ---------- TCP CONNECT ----------
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)

    print("Connecting...")

    sock.connect((BOARD_IP, BOARD_PORT))

    print(f"Connected to {BOARD_IP}:{BOARD_PORT}")

    frame_interval = 1.0 / FPS
    last_time = time.time()

    try:

        while True:

            ret, frame = cap.read()

            # Restart video when finished
            if not ret:
                print("Restarting video...")
                cap.set(cv2.CAP_PROP_POS_FRAMES, 0)
                continue

            # Resize to FPGA resolution
            frame = cv2.resize(
                frame,
                (WIDTH, HEIGHT),
                interpolation=cv2.INTER_LINEAR
            )

            # OpenCV BGR → RGB888
            frame_rgb = cv2.cvtColor(
                frame,
                cv2.COLOR_BGR2RGB
            )

            # Convert to raw bytes
            frame_bytes = frame_rgb.tobytes()

            # Send frame
            sock.sendall(frame_bytes)

            # FPS control
            elapsed = time.time() - last_time
            sleep_time = frame_interval - elapsed

            if sleep_time > 0:
                time.sleep(sleep_time)

            last_time = time.time()

    except KeyboardInterrupt:
        print("Stopped by user")

    except Exception as e:
        print(f"ERROR: {e}")

    finally:

        cap.release()
        sock.close()

        print("Connection closed")


if __name__ == "__main__":
    main()