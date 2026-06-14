#pragma once

#include <amqpcpp.h>
#include <amqpcpp/linux_tcp.h> // Required for AMQP::TcpConnection
#include <iostream>
#include <string>

// Respecting your declaration preference
using String = std::string;

class LoudnessConsumer {
private:
    AMQP::TcpConnection *connection;
    AMQP::TcpChannel *channel;

public:
    /**
     * Constructor initializes the connection and sets up the consumer.
     * @param handler An event loop handler (e.g., AMQP::LibEvHandler)
     */
    LoudnessConsumer(AMQP::TcpHandler *handler) {
        // Standard RabbitMQ port is 5672, using localhost with default guest credentials
        AMQP::Address address("amqp://guest:guest@localhost:5672/");

        connection = new AMQP::TcpConnection(handler, address);
        channel = new AMQP::TcpChannel(connection);

        // Declare the queue to ensure it exists
        channel->declareQueue("loudness-tasks");

        // Start consuming from the queue
        channel->consume("loudness-tasks")
            .onReceived([this](const AMQP::Message &message, uint64_t deliveryTag, bool redelivered) {

                // AMQP message bodies are NOT null-terminated, so we must use bodySize()
                String payload(message.body(), message.bodySize());

                // Simple parsing logic: Assumes payload is formatted as "UUID,filepath"
                size_t delimiterPos = payload.find(',');

                if (delimiterPos != String::npos) {
                    String uuid = payload.substr(0, delimiterPos);
                    String filepath = payload.substr(delimiterPos + 1);

                    // Route to the single processing method
                    this->processTask(uuid, filepath);
                } else {
                    std::cerr << "[Error] Malformed message. Expected 'UUID,filepath'. Got: " << payload << std::endl;
                }

                // Acknowledge the message so RabbitMQ removes it from the queue
                channel->ack(deliveryTag);
            });
    }

    ~LoudnessConsumer() {
        delete channel;
        delete connection;
    }

    /**
     * Single method to receive and print the data.
     */
    void processTask(const String& uuid, const String& filepath) {
        std::cout << "--- New Loudness Task Received ---" << std::endl;
        std::cout << "UUID:     " << uuid << std::endl;
        std::cout << "Filepath: " << filepath << std::endl;
        std::cout << "----------------------------------" << std::endl;
    }
};