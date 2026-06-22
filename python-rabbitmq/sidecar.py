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
from urllib.parse import urlparse

# Read configuration from environment variables with fallbacks
RABBITMQ_URL = os.getenv('RABBITMQ_URL', 'amqp://guest:guest@rabbitmq:5672/')
CPP_ENDPOINT = os.getenv('CPP_ENDPOINT', 'http://localhost:8080/api/v1/analysis/file')
LOG_LEVEL = os.getenv('LOG_LEVEL', 'INFO').upper()

# Support override via command-line arguments:
if len(sys.argv) > 1 and sys.argv[1]:
    RABBITMQ_URL = sys.argv[1]
if len(sys.argv) > 2 and sys.argv[2]:
    CPP_ENDPOINT = sys.argv[2]
if len(sys.argv) > 3 and sys.argv[3]:
    LOG_LEVEL = sys.argv[3].upper()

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

        # Parse the JSON response from C++
        result_data = response.json()
        loudness = result_data.get("input_integrated")
        error_msg = result_data.get("error")

        bpm = None
        if not error_msg:
            try:
                bpm_response = requests.post(
                    CPP_ENDPOINT+"/bpm",
                    params={"filepath": filepath},
                    timeout=3600
                )
                bpm_response.raise_for_status()
                bpm_data = bpm_response.json()
                bpm = bpm_data.get("bpm")
                if "error" in bpm_data:
                    error_msg = bpm_data.get("error")
            except Exception as e:
                error_msg = f"BPM analysis failed: {e}"

        print(f"[✓] C++ finished task {song_id} successfully. Loudness: {loudness} | BPM: {bpm}")

        # Prepare the response payload
        response_payload = {
            "songId": song_id,
            "lufs": loudness,
            "bpm": bpm
        }
        if error_msg:
            response_payload["error"] = error_msg

        # Publish the result to the response queue
        ch.basic_publish(
            exchange='',
            routing_key='handyjam.loudness.results',
            body=json.dumps(response_payload),
            properties=pika.BasicProperties(
                delivery_mode=2,  # make message durable
                content_type='application/json'
            )
        )
        print(f"[✓] Published result for task {song_id} to handyjam.loudness.results")

        ch.basic_ack(delivery_tag=method.delivery_tag)

    except json.JSONDecodeError:
        print(f"[Error] RabbitMQ message was not valid JSON: {body}", file=sys.stderr)

    except requests.exceptions.RequestException as e:
        print(f"[X] C++ Endpoint failed/timed out for {song_id}: {e}", file=sys.stderr)

def safe_declare_queue(connection, channel, queue_name):
    try:
        # Check if queue exists passively
        channel.queue_declare(queue=queue_name, passive=True)
        print(f" [*] Queue '{queue_name}' already exists.")
        return channel
    except (pika.exceptions.AMQPChannelError, pika.exceptions.ChannelClosedByBroker):
        # Channel is closed due to 404, open a new channel and declare actively
        new_channel = connection.channel()
        new_channel.queue_declare(queue=queue_name, durable=True)
        print(f" [+] Queue '{queue_name}' did not exist. Created it.")
        return new_channel

def main():
    # Setup connection parameters from URL
    parameters = pika.URLParameters(RABBITMQ_URL)

    parsed_url = urlparse(RABBITMQ_URL)
    rabbitmq_display_name = f"{parsed_url.hostname}:{parsed_url.port or 5672}" if parsed_url.hostname else "configured URL"

    print(f"RabbitMQ url set to {rabbitmq_display_name}")

    connection = None
    retry_count = 0
    max_retries = 15
    retry_delay = 2  # Start with a 2-second delay

    # Retry loop to wait for RabbitMQ startup sequence to finish
    while retry_count < max_retries:
        try:
            print(f" [*] Connecting to RabbitMQ at {rabbitmq_display_name} (Attempt {retry_count + 1}/{max_retries})...")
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

    # Declare queues only if they do not exist
    channel = safe_declare_queue(connection, channel, 'handyjam.loudness.tasks')
    channel = safe_declare_queue(connection, channel, 'handyjam.loudness.results')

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

