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
import time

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
            CPP_ENDPOINT+"/loudness",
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
    # Setup credentials and connection parameters
    credentials = pika.PlainCredentials(RABBIT_USER, RABBIT_PASS)
    parameters = pika.ConnectionParameters(
        host=RABBIT_HOST,
        port=RABBIT_PORT,
        credentials=credentials
    )

    connection = None
    retry_count = 0
    max_retries = 15
    retry_delay = 2  # Start with a 2-second delay

    # Retry loop to wait for RabbitMQ startup sequence to finish
    while retry_count < max_retries:
        try:
            print(f" [*] Connecting to RabbitMQ at {RABBIT_HOST}:{RABBIT_PORT} (Attempt {retry_count + 1}/{max_retries})...")
            connection = pika.BlockingConnection(parameters)
            print(" [+] Successfully connected to RabbitMQ!")
            break
        except (pika.exceptions.AMQPConnectionError, pika.exceptions.AMQPChannelError) as e:
            retry_count += 1
            if retry_count >= max_retries:
                print(f" [!] CRITICAL: Could not connect to RabbitMQ after {max_retries} attempts. Exiting.")
                sys.exit(1)

            print(f" [!] RabbitMQ connection failed. Retrying in {retry_delay} seconds...")
            time.sleep(retry_delay)
            # Optional: Exponential backoff caps at 10 seconds to avoid infinite waiting
            retry_delay = min(retry_delay * 1.5, 10)

    # Now that connection is guaranteed, set up the channel
    channel = connection.channel()
    # channel.queue_declare(queue='handyjam.loudness.tasks')

    # THE MAGIC FIX: Tell RabbitMQ to only give this worker 1 unacknowledged message at a time.
    channel.basic_qos(prefetch_count=1)

    # Bind the queue to our callback
    channel.basic_consume(
        queue='handyjam.loudness.tasks',
        on_message_callback=callback,
        auto_ack=False # Must be False so we can manually ack after HTTP finishes
    )

    print(f" [*] Forwarding tasks to {CPP_ENDPOINT+'/loudness'}")
    print(" [*] Waiting for messages. To exit press CTRL+C")

    try:
        channel.start_consuming()
    except KeyboardInterrupt:
        print("\nShutting down gracefully...")
        channel.stop_consuming()
    finally:
        if connection and not connection.is_closed:
            connection.close()

if __name__ == '__main__':
    main()
