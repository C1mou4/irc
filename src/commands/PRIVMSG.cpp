#include "../../inc/CommandHandler.hpp"



void CommandHandler::HandlePRIVMSG(const std::vector<std::string> &parts, Client & client, Server &server)
{
	if (!client.isAuthenticated)
		return client.sendCodeResponse(451, "You have not registered", "PRIVMSG");
	if (parts.size() < 3)
		return client.sendCodeResponse(411, "No text to send", "PRIVMSG");

	std::string target = parts[1];
	std::string msg = ":" + client.nickname + "!" + client.username + "@irctic.com PRIVMSG " + target + " ";

	for (size_t i = 2; i < parts.size(); i++)
	{
		msg += parts[i];
		if (i < parts.size() - 1)
			msg += " ";
	}
	msg += "\r\n";



	if (target[0] == '#')
	{
		Channel *channel = server.getChannelByName(target);
		if (!channel)
			return client.sendCodeResponse(403, "No such channel", target);
		if (!channel->getMembers()[client.id])
			return client.sendCodeResponse(442, "You're not on that channel", target);
		if (channel->isKicked(client.id))
			return client.sendCodeResponse(417, "Cannot join channel (+b)", target);
		channel->broadcast(msg, server, &client);
	}
	else if (target != client.nickname)
	{
		std::cout << "Sending message to " << target << std::endl;
		Client *targetClientPtr = server.getClientByName(target);
		if (!targetClientPtr)
			return client.sendCodeResponse(401, "No such nick/channel", target);
		if (!targetClientPtr->isAuthenticated)
			return client.sendCodeResponse(401, "No such nick/channel", target);
		targetClientPtr->sendMessage(msg);
	}
	else
	{
		client.sendCodeResponse(400, "Cannot send messages to yourself", target);
	}

	if (msg.back() == '\n')
		msg.pop_back();

	Logger::Log(LogLevel::INFO, std::string(client.getName() + " sent a message to " + target + ": " + msg));

	return ;
}
