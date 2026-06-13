# /// script
# dependencies = [
#   "pika",
#   "requests",
# ]
# ///

import os
import sys
import pika
import requests
import json

# Read configuration from environment variables with fallbacks
RABBIT_HOST = os.getenv('RABBIT_HOST', 'rabbitmq')
RABBIT_PORT = int(os.getenv('RABBIT_PORT', 5672))
RABBIT_USER = os.getenv('RABBIT_USER', 'guest')
RABBIT_PASS = os.getenv('RABBIT_PASS', 'guest')
CPP_ENDPOINT = os.getenv('CPP_ENDPOINT', 'http://localhost:8080/api/v1/analysis/file')

def callback(ch, method, properties, body):
    try:
        # Parse the incoming JSON from RabbitMQ
        payload = body.decode('utf-8')
        data = json.loads(payload)

        # Read the exact keys defined in your Go struct
        song_id = data.get("songId")
        filepath = data.get("filePath")

        if not filepath:
            print("[Error] JSON missing 'filePath' key.", file=sys.stderr)
            ch.basic_ack(delivery_tag=method.delivery_tag)
            return

        print(f"[*] Forwarding to C++ | SongID: {song_id} | File: {filepath}")

        # Forward to C++ using the "file" key your C++ logger expects
        response = requests.post(
            CPP_ENDPOINT,
            params={"filepath": filepath},
            timeout=3600
        )

        response.raise_for_status()

        print(f"[✓] C++ finished task {song_id} successfully.")
        ch.basic_ack(delivery_tag=method.delivery_tag)

    except json.JSONDecodeError:
        print(f"[Error] RabbitMQ message was not valid JSON: {body}", file=sys.stderr)
        ch.basic_ack(delivery_tag=method.delivery_tag)

    except requests.exceptions.RequestException as e:
        print(f"[X] C++ Endpoint failed/timed out for {song_id}: {e}", file=sys.stderr)
        ch.basic_nack(delivery_tag=method.delivery_tag, requeue=True)

def main():
    # Setup credentials and connection
    credentials = pika.PlainCredentials(RABBIT_USER, RABBIT_PASS)
    parameters = pika.ConnectionParameters(
        host=RABBIT_HOST,
        port=RABBIT_PORT,
        credentials=credentials
    )

    connection = pika.BlockingConnection(parameters)
    channel = connection.channel()

    channel.queue_declare(queue='loudness-tasks')

    # THE MAGIC FIX: Tell RabbitMQ to only give this worker 1 unacknowledged message at a time.
    channel.basic_qos(prefetch_count=1)

    # Bind the queue to our callback
    channel.basic_consume(
        queue='loudness-tasks',
        on_message_callback=callback,
        auto_ack=False # Must be False so we can manually ack after HTTP finishes
    )

    print(f" [*] Connected to RabbitMQ at {RABBIT_HOST}:{RABBIT_PORT}")
    print(f" [*] Forwarding tasks to {CPP_ENDPOINT}")
    print(" [*] Waiting for messages. To exit press CTRL+C")

    try:
        channel.start_consuming()
    except KeyboardInterrupt:
        print("\nShutting down gracefully...")
        channel.stop_consuming()
    finally:
        connection.close()

if __name__ == '__main__':
    main()