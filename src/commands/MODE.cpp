#include "../../inc/CommandHandler.hpp"

// Gère la commande IRC MODE pour les channels (modes +i, +t, +k, +l, +o, etc.)
void CommandHandler::HandleMODE(const std::vector<std::string> &parts, Client & client, Server &server)
{
	// Vérifie le bon nombre d'arguments pour la commande MODE
	if (parts.size() < 3 || parts.size() > 4)
		return client.sendCodeResponse(461, "Not enough parameters", "MODE");
	Channel *channel = server.getChannelByName(parts[1]);
	// Seul un opérateur du channel peut changer les modes
	if (!client.isOperatorIn(channel))
		return client.sendCodeResponse(482, "You're not channel operator", parts[1]);
	if (!channel)
		return client.sendCodeResponse(403, "No such channel", parts[1]);

	std::string mode = parts[2]; // Le flag de mode à appliquer
	if (mode == "+i")
	{
		// Active le mode "invite only" (seuls les invités peuvent rejoindre)
		channel->inviteOnly = true;
		channel->broadcast(":irctic.com MODE " + channel->name + " +i", server); // RPL_CHANNELMODEIS
	}
	else if (mode == "-i")
	{
		// Désactive le mode "invite only"
		channel->inviteOnly = false;
		channel->broadcast(":irctic.com MODE " + channel->name + " -i", server); // RPL_CHANNELMODEIS
	}
	else if (mode == "+t")
	{
		// Seuls les opérateurs peuvent changer le topic
		channel->anyoneCanChangeTopic = false;
		channel->broadcast(":irctic.com MODE " + channel->name + " +t", server); // RPL_CHANNELMODEIS
	}
	else if (mode == "-t")
	{
		// Tout le monde peut changer le topic
		channel->anyoneCanChangeTopic = true;
		channel->broadcast(":irctic.com MODE " + channel->name + " -t", server); // RPL_CHANNELMODEIS
	}
	else if (mode == "+k")
	{
		// Définit un mot de passe (clé) pour rejoindre le channel
		if (parts.size() != 4)
			return client.sendCodeResponse(461, "Not enough parameters", "MODE +k");
		channel->password = parts[3];
		channel->broadcast(":irctic.com MODE " + channel->name + " +k " + channel->password + "", server); // RPL_CHANNELMODEIS
	}
	else if (mode == "-k")
	{
		// Retire le mot de passe du channel
		channel->password = "";
		channel->broadcast(":irctic.com MODE " + channel->name + " -k", server); // RPL_CHANNELMODEIS
	}
	else if (mode == "+l")
	{
		// Définit une limite d'utilisateurs sur le channel
		if (parts.size() != 4)
			return client.sendCodeResponse(461, "Not enough parameters", "MODE +l");
		channel->limit = std::stoi(parts[3]);
		channel->broadcast(":irctic.com MODE " + channel->name + " +l " + std::to_string(channel->limit) + "", server); // RPL_CHANNELMODEIS
	}
	else if (mode == "-l")
	{
		// Retire la limite d'utilisateurs
		channel->limit = 0;
		channel->broadcast(":irctic.com MODE " + channel->name + " -l", server); // RPL_CHANNELMODEIS
	}
	else if (mode == "+o")
	{
		// Donne les droits d'opérateur à un utilisateur du channel
		if (parts.size() != 4)
			return client.sendCodeResponse(461, "Not enough parameters", "MODE +o");
		unsigned int clientIdToOp = server.getClientIdByName(parts[3]);
		if (clientIdToOp > 0)
		{
			channel->addOperator(clientIdToOp);
			channel->broadcast(":irctic.com MODE " + channel->name + " +o " + parts[3] + "", server); // RPL_CHANNELMODEIS
		}
		else
			client.sendCodeResponse(401, "No such nick/channel", parts[3]);
	}
	else if (mode == "-o")
	{
		// Retire les droits d'opérateur à un utilisateur du channel
		if (parts.size() != 4)
			return client.sendCodeResponse(461, "Not enough parameters", "MODE -o");
		unsigned int clientIdToDeop = server.getClientIdByName(parts[3]);
		if (clientIdToDeop > 0)
		{
			channel->removeOperator(clientIdToDeop);
			channel->broadcast(":irctic.com MODE " + channel->name + " -o " + parts[3] + "", server); // RPL_CHANNELMODEIS
		}
		else
			return client.sendCodeResponse(401, "No such nick/channel", parts[3]);
	}
	else
		// Flag de mode inconnu ou non supporté
		return client.sendCodeResponse(501, "Unknown MODE flag", mode);
}
