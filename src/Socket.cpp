#include "../inc/Socket.hpp"

// === SOCKET D'ECOUTE SERVEUR ===
// cree le sock pr le serv, met en non-blok pr gerer bcp client (poll)
Socket::Socket(int port) : _port(port)
{
	_socket_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (_socket_fd == -1)
		throw std::runtime_error("Socket creation failed"); // si ca fail ici c mort

	Logger::Log(LogLevel::INFO, "Running Listening Socket on fd " + std::to_string(_socket_fd) + "...");
	try
	{
		std::memset(&_socket, 0, sizeof(_socket));
		_socket.sin_family = AF_INET;
		_socket.sin_port = htons(_port);
		_socket.sin_addr.s_addr = INADDR_ANY; // tte les ip peuvent co
		int opt = 1;
		// reuse port sinon relance = erreur
		if (setsockopt(_socket_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
		{
			perror("setsockopt");
			exit(EXIT_FAILURE);
		}

		if (bind(_socket_fd, (struct sockaddr *)&_socket, sizeof(_socket)) < 0)
		{
			close(_socket_fd);
			throw std::runtime_error("Failed to bind socket" + std::to_string(_socket_fd)); // deja un prog sur ce port ?
		}

		if (listen(_socket_fd, 10) == -1)
		{
			close(_socket_fd);
			throw std::runtime_error("Failed to listen on socket"); // Impossible de passer en mode écoute
		}

		setNonBlocking();
	}
	catch(const std::exception &e)
	{
		throw std::runtime_error(e.what());
	}
}
// Constructeur pour un socket client déjà accepté (fd donné par accept)
// Utilisé pour chaque client IRC connecté
Socket::Socket(int fd, int port) : _port(port)
{
	_socket_fd = fd;
	try {
		setNonBlocking(); // Toujours non-bloquant pour éviter de bloquer le serveur
    }
    catch(const std::exception &e)
    {
        throw std::runtime_error("Failed to set socket with to non blocking" + std::string(e.what()));
	}
}

// Constructeur de déplacement : transfère la propriété du socket (C++ moderne)
Socket::Socket(Socket&& other) noexcept
	: _socket_fd(other._socket_fd),
	_socket(other._socket),
	_port(other._port)
{
	other._socket_fd = -1; // Marque comme déplacé pour éviter un double close
}
// Opérateur d'affectation par déplacement (C++ moderne)
Socket& Socket::operator=(Socket&& other) noexcept
{
	if (this == &other)
		return *this;
	if (_socket_fd >= 0)
		close(_socket_fd);
	_socket_fd = other._socket_fd;
	_socket = other._socket;
	_port = other._port;
	other._socket_fd = -1; // Marque comme déplacé pour éviter un double close
	return *this;
}
// Destructeur : ferme le socket si encore ouvert
Socket::~Socket()
{
	if (_socket_fd >= 0)
	{
		close(_socket_fd);
	}
}

// Envoie des données sur le socket (utilisé pour les messages IRC)
void Socket::sendData(const std::string & data)
{
	ssize_t sent = send(_socket_fd, data.c_str(), data.length(), 0);
	if (sent < 0)
		throw std::runtime_error("Failed to send data"); // Gestion d'erreur réseau
}

// Reçoit des données du socket (lecture de messages IRC)
std::string Socket::receiveData()
{
	std::string data;
	char buffer[512];
	ssize_t received;

	Logger::Log(LogLevel::INFO, "Receiving data...");
	received = recv(_socket_fd, buffer, sizeof(buffer), 0);
	if (received > 0)
		data.append(buffer, received);
	else if (received <= 0)
	{
		Logger::Log(LogLevel::WARNING, "Failed to receive data"); // Peut signaler une déconnexion ou erreur
		return "";
	}

	return data;
}

// Passe le socket en mode non-bloquant (obligatoire pour poll/select/epoll en IRC)
void Socket::setNonBlocking()
{
	if (fcntl(_socket_fd, F_SETFL, O_NONBLOCK) == -1)
		throw std::runtime_error("Failed to set non-blocking mode on socket " + std::to_string(_socket_fd));
}
