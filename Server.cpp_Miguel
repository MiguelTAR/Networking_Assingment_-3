#include <fstream>
#include <vector>
#include <sstream>
#include <iostream>
#include <cstring>
#include <string>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <cerrno>
#include <cstdio>

// ============================================================
// Discussion Board Protocol v1
// TCP Server
//
// Server IP: 172.16.5.12
// TCP Port: 5000
//
// Supported commands:
// POST, MULTI, GETALL, QUIT
//
// Protocol message terminator: <END>
// Field separator: |
//
// Author and topic are optional.
// Message content is required.
// ============================================================


// ============================================================
// POST STRUCTURE
// ============================================================

// Represents one discussion board post.
// Protocol v1: Author and topic are optional.
// Message content is required.

struct Post
{
    std::string author;
    std::string topic;
    std::string message;
};


// ============================================================
// SAVE POSTS
// ============================================================

// Save all discussion posts to posts.txt.
// Uses a temporary file to reduce the risk of losing existing
// data if a write fails.

bool savePosts(const std::vector<Post>& posts)
{
    std::ofstream file(
        "posts.tmp",
        std::ios::binary | std::ios::trunc
    );

    if (!file.is_open())
    {
        std::cerr << "Error: Could not open posts.tmp\n";
        return false;
    }

    for (const Post& post : posts)
    {
        // Store field lengths to preserve special characters.
        file << post.author.size() << ' '
             << post.topic.size() << ' '
             << post.message.size() << '\n';

        // Write the actual field contents.
        file.write(
            post.author.data(),
            post.author.size()
        );

        file.write(
            post.topic.data(),
            post.topic.size()
        );

        file.write(
            post.message.data(),
            post.message.size()
        );

        if (!file)
        {
            std::cerr << "Error: Failed to write post.\n";
            return false;
        }
    }

    file.flush();

    if (!file.good())
    {
        std::cerr << "Error: Failed to save posts.\n";
        return false;
    }

    file.close();

    if (!file)
    {
        std::cerr << "Error: Failed to close storage file.\n";
        return false;
    }

    // Replace existing storage with completed temporary file.
    if (std::rename("posts.tmp", "posts.txt") != 0)
    {
        std::cerr << "Error: Could not replace posts.txt.\n";
        return false;
    }

    return true;
}


// ============================================================
// LOAD POSTS
// ============================================================

// Load previously saved discussion posts from posts.txt.

bool loadPosts(std::vector<Post>& posts)
{
    std::ifstream file(
        "posts.txt",
        std::ios::binary
    );

    if (!file.is_open())
    {
        // No storage file is normal on first startup.
        return true;
    }

    std::vector<Post> loadedPosts;

    while (file.peek() != EOF)
    {
        size_t authorLength;
        size_t topicLength;
        size_t messageLength;

        // Read the three field lengths.
        if (!(file >> authorLength
                   >> topicLength
                   >> messageLength))
        {
            std::cerr << "Error: Invalid storage format.\n";
            return false;
        }

        // Consume newline following the lengths.
        if (file.get() != '\n')
        {
            std::cerr << "Error: Invalid storage separator.\n";
            return false;
        }

        Post post;

        post.author.resize(authorLength);
        post.topic.resize(topicLength);
        post.message.resize(messageLength);

        // Read the exact number of bytes for each field.
        file.read(
            post.author.data(),
            authorLength
        );

        file.read(
            post.topic.data(),
            topicLength
        );

        file.read(
            post.message.data(),
            messageLength
        );

        if (!file)
        {
            std::cerr << "Error: Incomplete stored post.\n";
            return false;
        }

        loadedPosts.push_back(post);
    }

    posts = std::move(loadedPosts);

    return true;
}


// ============================================================
// MAIN TCP SERVER
// ============================================================

int main()
{
    // --------------------------------------------------------
    // Step 1: Create TCP socket
    // --------------------------------------------------------

    int serverSocket = socket(
        AF_INET,
        SOCK_STREAM,
        0
    );

    if (serverSocket < 0)
    {
        std::cerr << "Socket creation failed\n";
        return 1;
    }


    // --------------------------------------------------------
    // Step 2: Allow port reuse
    // --------------------------------------------------------

    int opt = 1;

    setsockopt(
        serverSocket,
        SOL_SOCKET,
        SO_REUSEADDR,
        &opt,
        sizeof(opt)
    );


    // --------------------------------------------------------
    // Step 3: Configure server address
    // --------------------------------------------------------

    sockaddr_in serverAddr{};

    serverAddr.sin_family = AF_INET;

    // Listen on all local IPv4 interfaces.
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    serverAddr.sin_port = htons(5000);


    // --------------------------------------------------------
    // Step 4: Bind socket
    // --------------------------------------------------------

    if (bind(
            serverSocket,
            (sockaddr*)&serverAddr,
            sizeof(serverAddr)
        ) < 0)
    {
        std::cerr << "Bind failed\n";

        close(serverSocket);
        return 1;
    }

    std::cout
        << "TCP Server configured for port 5000...\n";


    // --------------------------------------------------------
    // Step 5: Listen for connections
    // --------------------------------------------------------

    if (listen(serverSocket, 5) < 0)
    {
        std::cerr << "Listen failed\n";

        close(serverSocket);
        return 1;
    }

    std::cout
        << "Server listening for TCP connections...\n";


    // --------------------------------------------------------
    // Step 6: Accept a client
    // --------------------------------------------------------

    sockaddr_in clientAddr{};

    socklen_t clientLen = sizeof(clientAddr);

    int clientSocket = accept(
        serverSocket,
        (sockaddr*)&clientAddr,
        &clientLen
    );

    if (clientSocket < 0)
    {
        std::cerr << "Accept failed\n";

        close(serverSocket);
        return 1;
    }

    std::cout << "Client connected successfully!\n";


    // --------------------------------------------------------
    // Step 7: Initialize discussion board storage
    // --------------------------------------------------------

    std::vector<Post> posts;

    // Load previously saved posts.
    if (!loadPosts(posts))
    {
        std::cerr << "Failed to load saved posts.\n";

        close(clientSocket);
        close(serverSocket);

        return 1;
    }

    std::cout
        << "Loaded "
        << posts.size()
        << " saved discussion posts.\n";


    // --------------------------------------------------------
    // Step 8: Initialize protocol framing
    // --------------------------------------------------------

    // Protocol v1 assumption:
    // Every complete message ends with <END>.

    char buffer[1024];

    std::string receivedData;

    const std::string delimiter = "<END>";

    const size_t MAX_MESSAGE_SIZE = 65536;

    // Tracks whether the client requested QUIT.
    bool clientRequestedQuit = false;


    // --------------------------------------------------------
    // Step 9: Receive TCP data
    // --------------------------------------------------------

    while (true)
    {
        ssize_t bytesReceived = recv(
            clientSocket,
            buffer,
            sizeof(buffer),
            0
        );

        if (bytesReceived < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }

            std::cerr << "Receive failed\n";
            break;
        }

        if (bytesReceived == 0)
        {
            std::cout << "Client disconnected.\n";
            break;
        }

        // Accumulate received TCP bytes.
        receivedData.append(
            buffer,
            bytesReceived
        );


        // ----------------------------------------------------
        // Step 10: Extract complete protocol messages
        // ----------------------------------------------------

        size_t delimiterPosition;

        while (
            (delimiterPosition = receivedData.find(delimiter))
            != std::string::npos
        )
        {
            // Reject oversized complete messages.
            if (delimiterPosition > MAX_MESSAGE_SIZE)
            {
                std::cerr
                    << "Message size limit exceeded.\n";

                close(clientSocket);
                close(serverSocket);

                return 1;
            }

            // Extract message without <END>.
            std::string message =
                receivedData.substr(
                    0,
                    delimiterPosition
                );

            // Remove processed message from buffer.
            receivedData.erase(
                0,
                delimiterPosition + delimiter.length()
            );

            std::cout
                << "Complete protocol message: "
                << message
                << std::endl;


            // ------------------------------------------------
            // Step 11: Process protocol commands
            // ------------------------------------------------

            std::string response;


            // =================================================
            // POST COMMAND
            // =================================================

            if (message.rfind("POST|", 0) == 0)
            {
                // Find the three field separators.
                size_t firstPipe = message.find('|');

                size_t secondPipe = message.find(
                    '|',
                    firstPipe + 1
                );

                size_t thirdPipe = std::string::npos;

                if (secondPipe != std::string::npos)
                {
                    thirdPipe = message.find(
                        '|',
                        secondPipe + 1
                    );
                }

                // Validate field positions.
                if (secondPipe == std::string::npos ||
                    thirdPipe == std::string::npos)
                {
                    response =
                        "ERROR|Missing Fields<END>";
                }
                else
                {
                    // Extract post fields.
                    std::string author = message.substr(
                        firstPipe + 1,
                        secondPipe - firstPipe - 1
                    );

                    std::string topic = message.substr(
                        secondPipe + 1,
                        thirdPipe - secondPipe - 1
                    );

                    std::string content = message.substr(
                        thirdPipe + 1
                    );

                    // Author and topic may be empty.
                    // Message content is required.
                    if (content.empty())
                    {
                        response =
                            "ERROR|Invalid Post Format<END>";
                    }
                    else
                    {
                        // Add valid post to memory.
                        posts.push_back({
                            author,
                            topic,
                            content
                        });

                        // Save updated discussion board.
                        if (savePosts(posts))
                        {
                            std::cout
                                << "New post stored!\n";

                            std::cout
                                << "Author: "
                                << author
                                << '\n';

                            std::cout
                                << "Topic: "
                                << topic
                                << '\n';

                            std::cout
                                << "Message: "
                                << content
                                << '\n';

                            response =
                                "OK|Post Added<END>";
                        }
                        else
                        {
                            // Undo memory addition if saving fails.
                            posts.pop_back();

                            response =
                                "ERROR|Internal Server Error<END>";
                        }
                    }
                }
            }


            // =================================================
            // MULTI COMMAND
            // =================================================

            else if (message.rfind("MULTI|", 0) == 0)
            {
                // Read the MULTI request line by line.
                std::istringstream stream(message);

                std::string line;

                // First line contains MULTI|count.
                std::getline(stream, line);

                std::string countText = line.substr(6);

                int expectedCount = 0;

                bool validCollection = true;

                // Validate declared post count.
                try
                {
                    size_t parsedCharacters = 0;

                    expectedCount = std::stoi(
                        countText,
                        &parsedCharacters
                    );

                    if (
                        parsedCharacters != countText.size() ||
                        expectedCount <= 0 ||
                        expectedCount > 100
                    )
                    {
                        validCollection = false;
                    }
                }
                catch (...)
                {
                    validCollection = false;
                }

                // Collect posts before saving.
                std::vector<Post> newPosts;

                if (validCollection)
                {
                    // Read individual post lines.
                    while (std::getline(stream, line))
                    {
                        // Ignore one trailing blank line.
                        if (line.empty() &&
                            stream.peek() == EOF)
                        {
                            break;
                        }

                        size_t firstPipe = line.find('|');

                        size_t secondPipe =
                            std::string::npos;

                        if (firstPipe != std::string::npos)
                        {
                            secondPipe = line.find(
                                '|',
                                firstPipe + 1
                            );
                        }

                        // Validate required field positions.
                        if (
                            firstPipe == std::string::npos ||
                            secondPipe == std::string::npos
                        )
                        {
                            validCollection = false;
                            break;
                        }

                        std::string author = line.substr(
                            0,
                            firstPipe
                        );

                        std::string topic = line.substr(
                            firstPipe + 1,
                            secondPipe - firstPipe - 1
                        );

                        std::string content = line.substr(
                            secondPipe + 1
                        );

                        // Message must not be empty.
                        if (content.empty())
                        {
                            validCollection = false;
                            break;
                        }

                        newPosts.push_back({
                            author,
                            topic,
                            content
                        });
                    }

                    // Validate actual number of posts.
                    if (
                        newPosts.size() !=
                        static_cast<size_t>(expectedCount)
                    )
                    {
                        validCollection = false;
                    }
                }

                if (!validCollection)
                {
                    response =
                        "ERROR|Invalid Collection<END>";
                }
                else
                {
                    // Remember original number of posts.
                    size_t originalSize = posts.size();

                    // Add validated posts.
                    posts.insert(
                        posts.end(),
                        newPosts.begin(),
                        newPosts.end()
                    );

                    // Save updated discussion board.
                    if (savePosts(posts))
                    {
                        std::cout
                            << "MULTI request accepted: "
                            << newPosts.size()
                            << " posts stored and saved.\n";

                        response =
                            "OK|" +
                            std::to_string(newPosts.size()) +
                            " Posts Added<END>";
                    }
                    else
                    {
                        // Undo memory changes on save failure.
                        posts.resize(originalSize);

                        response =
                            "ERROR|Internal Server Error<END>";
                    }
                }
            }


            // =================================================
            // GETALL COMMAND
            // =================================================

            else if (message == "GETALL")
            {
                // Begin response with total post count.
                response =
                    "POSTS|" +
                    std::to_string(posts.size());

                // Append every stored post.
                for (const Post& post : posts)
                {
                    response += "\n";

                    response += post.author;
                    response += "|";

                    response += post.topic;
                    response += "|";

                    response += post.message;
                }

                // Terminate complete response.
                response += "\n<END>";

                std::cout
                    << "GETALL request processed: "
                    << posts.size()
                    << " posts returned.\n";
            }


            // =================================================
            // QUIT COMMAND
            // =================================================

            else if (message == "QUIT")
            {
                // End current client session.
                response = "BYE<END>";

                clientRequestedQuit = true;

                std::cout
                    << "Client requested QUIT.\n";
            }


            // =================================================
            // UNKNOWN COMMAND
            // =================================================

            else
            {
                response =
                    "ERROR|Unknown Command<END>";
            }


            // ------------------------------------------------
            // Step 12: Send complete server response
            // ------------------------------------------------

            size_t totalSent = 0;

            while (totalSent < response.size())
            {
                ssize_t bytesSent = send(
                    clientSocket,
                    response.data() + totalSent,
                    response.size() - totalSent,
                    MSG_NOSIGNAL
                );

                if (bytesSent < 0 && errno == EINTR)
                {
                    continue;
                }

                if (bytesSent <= 0)
                {
                    std::cerr << "Send failed\n";
                    break;
                }

                totalSent += bytesSent;
            }

            if (totalSent != response.size())
            {
                std::cerr
                    << "Unable to send complete response.\n";

                close(clientSocket);
                close(serverSocket);

                return 1;
            }

            // Stop processing after QUIT.
            if (clientRequestedQuit)
            {
                break;
            }

        } // End of inner message-processing loop


        // Exit receiving loop after QUIT.
        if (clientRequestedQuit)
        {
            break;
        }


        // Prevent unlimited buffering of incomplete messages.
        if (receivedData.size() > MAX_MESSAGE_SIZE)
        {
            std::cerr
                << "Message size limit exceeded.\n";

            break;
        }

    } // End of outer TCP receiving loop


    // --------------------------------------------------------
    // Step 13: Close sockets
    // --------------------------------------------------------

    close(clientSocket);

    close(serverSocket);

    return 0;
}
