//
// Created by seb on 27/04/2020.
//

#include <algorithm>
#include <random>
#include "NeuralNetwork.hpp"
#include "include/Helper.hpp"

NeuralNetwork::NeuralNetwork(size_t input, size_t output) : fitness(0), gen(randomGenerator()) {
	initInOut(input, output);
}

NeuralNetwork::~NeuralNetwork() {
	clearGraph();
}

void NeuralNetwork::initInOut(size_t input, size_t output) {
	this->inputs.reserve(input + BIAS);
	for (size_t i = 0; i < input; ++i) {
		this->inputs.emplace_back(createNoIDNode(i));
		this->inputs[i]->dontActivate = true;
	}
	for (size_t i = 0; i < BIAS; ++i) {
		this->inputs.emplace_back(createNoIDNode(input + i));
		this->inputs[input + i]->dontActivate = true;
		this->inputs[input + i]->activated = 1.0f;
	}

	this->outputs.reserve(output);
	for (size_t i = 0; i < output; ++i)
		this->outputs.emplace_back(createNoIDNode(input + BIAS + i));
}

void NeuralNetwork::update() {
	while (!toProcess.empty()) {

		auto tmp = toProcess.size();
		for (size_t i = 0; i < tmp && !toProcess.empty(); ++i) {
			std::shared_ptr<Node> poped = toProcess.front();
			toProcess.pop_front();

			poped->activate();

			for (auto const &elem : poped->connectionTo)
				if (std::find(toProcess.begin(), toProcess.end(), elem->to) == toProcess.end())
					toProcess.push_back(elem->to);
		}
	}
}

void NeuralNetwork::setInput(std::vector<float> input) {
	if (input.size() != this->inputs.size() - BIAS) {
		std::cout << WARNING(
			(input.size() > this->inputs.size() ? "Too much Input Data" : "Not enough Input data"))
			  << INFO(" NeuralNetwork::setInput") << " --> Got:" << input.size() << " Expected:"
			  << this->inputs.size() - BIAS << std::endl;
	}

	auto size = (input.size() < this->inputs.size() ? input.size() : this->inputs.size());
	for (size_t i = 0; i < size; ++i)
		this->inputs[i]->activated = input[i];
	for (auto &elem : this->inputs)
		this->toProcess.push_back(elem);
}

std::vector<float> NeuralNetwork::getOutput() {
	std::vector<float> out(this->outputs.size(), 0.0f);
	auto it = out.begin();
	for (auto const &elem: this->outputs) {
		*it = elem->activated;
		++it;
	}
	return out;
}

void NeuralNetwork::crossover(const std::shared_ptr<NeuralNetwork> &parent) {
	clearGraph();
	for (auto const &elem: parent->_nodes)
		this->_nodes.emplace(elem.first, createNoIDNode(elem.first));
	for (auto const &elem: parent->_connections) {
		this->_connections.emplace(elem.first, createNoIDConnection(elem.second->ID, this->_nodes[elem.second->from->ID], this->_nodes[elem.second->to->ID]));
		this->_connections[elem.first]->status = elem.second->status;
		this->_connections[elem.first]->weight = elem.second->weight;
	}

	this->inputs.clear();
	for (auto const &elem: parent->inputs) {
		inputs.emplace_back(this->_nodes[elem->ID]);
		this->_nodes[elem->ID]->dontActivate = true;
	}
	this->outputs.clear();
	for (auto const &elem: parent->outputs)
		outputs.emplace_back(this->_nodes[elem->ID]);

	fitness = parent->fitness;
	toProcess.clear();
}

/// NEAT crossover: matching genes come from either parent at random, disjoint and excess genes
/// from the fitter one (so the child keeps the fitter topology and never gets a loop)
void NeuralNetwork::crossover(const std::shared_ptr<NeuralNetwork> &parent1, const std::shared_ptr<NeuralNetwork> &parent2) {
	auto const &fitter = (parent2->fitness > parent1->fitness ? parent2 : parent1);
	auto const &other = (parent2->fitness > parent1->fitness ? parent1 : parent2);
	std::uniform_real_distribution<float> prct(0.0, 1.0);

	clearGraph();
	for (auto const &elem: fitter->_nodes)
		createNoIDNode(elem.first);
	for (auto const &elem: fitter->_connections) {
		auto match = other->_connections.find(elem.first);
		bool matching = match != other->_connections.end();
		auto connection = createNoIDConnection(elem.second->ID, this->_nodes[elem.second->from->ID], this->_nodes[elem.second->to->ID]);
		connection->weight = (matching && prct(gen) < 0.5f ? match->second->weight : elem.second->weight);
		connection->status = elem.second->status;
		if (matching && (!elem.second->status || !match->second->status))
			connection->status = prct(gen) >= CROSSOVER_DISABLED;
	}

	this->inputs.clear();
	for (auto const &elem: fitter->inputs) {
		inputs.emplace_back(this->_nodes[elem->ID]);
		this->_nodes[elem->ID]->dontActivate = true;
	}
	this->outputs.clear();
	for (auto const &elem: fitter->outputs)
		outputs.emplace_back(this->_nodes[elem->ID]);

	fitness = fitter->fitness;
	toProcess.clear();
}

void NeuralNetwork::mutation() {
	std::uniform_int_distribution<> dis(0, 10);
	std::uniform_real_distribution<float> prct(0.0, 1.0);

	for (int i = 0; i < MUT_NODE; ++i) {
		if (prct(gen) < MUT_NODE_VALUE)
			mutationNode();
	}
	for (int i = 0; i < MUT_CONNECTION; ++i)
		if (prct(gen) < MUT_CONNECTION_VALUE)
			mutationConnection();
	for (int i = 0; i < MUT_CONNECTION_STATUS; ++i)
		if (prct(gen) < MUT_CONNECTION_STATUS_VALUE)
			mutationConnectionStatus();
	for (int i = 0; i < MUT_WEIGHT; ++i)
		if (prct(gen) < MUT_WEIGHT_VALUE)
			mutationWeight();
	for (int i = 0; i < MUT_TOTAL_WEIGHT; ++i)
		if (prct(gen) < MUT_TOTAL_WEIGHT_VALUE)
			mutationTotalWeight();
}

void NeuralNetwork::mutationNode() {
	if (_connections.empty())
		return;
	std::uniform_int_distribution<> size(0, _connections.size() - 1);
	int tmp = size(gen);
	createNode(std::next(_connections.begin(), tmp)->second);
}

void NeuralNetwork::mutationConnection() {
	std::shared_ptr<Node> a;
	std::shared_ptr<Node> b;
	std::uniform_int_distribution<> size(0, _nodes.size() - 1);
	/// bounded number of tries: a fully connected network used to loop forever here
	bool found = false;
	for (int i = 0; i < MUT_CONNECTION_TRIES && !found; ++i) {
		int tmp = size(gen);
		a = std::next(_nodes.begin(), tmp)->second;
		tmp = size(gen);
		b = std::next(_nodes.begin(), tmp)->second;
		if (a == b or std::find(inputs.begin(), inputs.end(), b) != inputs.end() or std::find(outputs.begin(), outputs.end(), a) != outputs.end() or willItLoop(a, b))
			continue;

		bool exist = false;
		for (auto const &elem: a->connectionTo)
			if (elem->to == b)
				exist = true;
		found = !exist;
	}
	if (!found)
		return;
	std::uniform_real_distribution<float> weight(-WEIGHT, WEIGHT);
	auto newConnection = createConnection(a, b);
	newConnection->weight = weight(gen);
}

void NeuralNetwork::mutationConnectionStatus() {
	if (_connections.empty())
		return;
	std::uniform_int_distribution<> size(0, _connections.size() - 1);
	int tmp = size(gen);
	auto &connection = std::next(_connections.begin(), tmp)->second;
	connection->status = !connection->status;
}

void NeuralNetwork::mutationWeight() {
	if (_connections.empty())
		return;
	std::uniform_int_distribution<> size(0, _connections.size() - 1);
	std::uniform_real_distribution<float> weight(-WEIGHT_TUNE, WEIGHT_TUNE);
	int tmp = size(gen);
	std::next(_connections.begin(), tmp)->second->weight += weight(gen);
}

void NeuralNetwork::mutationTotalWeight() {
	if (_connections.empty())
		return;
	std::uniform_int_distribution<> size(0, _connections.size() - 1);
	std::uniform_real_distribution<float> weight(-WEIGHT, WEIGHT);
	int tmp = size(gen);
	std::next(_connections.begin(), tmp)->second->weight = weight(gen);
}

std::shared_ptr<Node> NeuralNetwork::createNode(float activated) {
	static size_t id = MAX_SIZE_INPUT;
	auto tmp = std::make_shared<Node>(id, activated);
	this->_nodes.emplace(id, tmp);
	id++;
	return tmp;
}

std::shared_ptr<Node> NeuralNetwork::createNoIDNode(int id) {
	auto existing = this->_nodes.find(id);
	if (existing != this->_nodes.end())
		return existing->second;
	auto tmp = std::make_shared<Node>(id, 0.0f);
	this->_nodes.emplace(id, tmp);
	return tmp;
}

std::shared_ptr<Node> NeuralNetwork::createNode(std::shared_ptr<Connection> &toSplit) {
//	static std::vector<std::tuple<int, int>> innovationNodes;

	std::shared_ptr<Node> newNode;
	for (int i = 0; i < innovationNodes.size(); ++i) {
		/// skip an innovation this network already has (same connection split twice)
		if (innovationNodes[i].first == toSplit->from->ID && innovationNodes[i].second == toSplit->to->ID
		    && this->_nodes.find(i + MAX_SIZE_INPUT) == this->_nodes.end()) {
			newNode = createNoIDNode(i + MAX_SIZE_INPUT);
			break;
		}
	}

	if (!newNode) {
		newNode = createNode();
		innovationNodes.emplace_back(std::pair<int, int>(toSplit->from->ID, toSplit->to->ID));
	}
	auto connec1 = createConnection(toSplit->from, newNode);
	auto connec2 = createConnection(newNode, toSplit->to);

	/// NEAT: the incoming link gets 1 and the outgoing one the old weight, so the output is unchanged at first
	connec1->weight = 1.0f;
	connec2->weight = toSplit->weight;
	toSplit->status = false;

	return newNode;
}

std::shared_ptr<Connection> NeuralNetwork::createConnection(std::shared_ptr<Node> from, std::shared_ptr<Node> to) {
//	static std::vector<std::tuple<int, int>> innovationConnection;
//	static size_t id = 0;

	for (int i = 0; i < innovationConnection.size(); ++i) {
		if (innovationConnection[i].first == from->ID && innovationConnection[i].second == to->ID) {
			return createNoIDConnection(i, from, to);
		}
	}

	auto tmp = std::make_shared<Connection>(innovationConnection.size());
	this->_connections.emplace(innovationConnection.size(), tmp);

	from->connectionTo.push_back(tmp);
	to->connectionFrom.push_back(tmp);
	tmp->from = from;
	tmp->to = to;
//	std::cout << INFO("NEW CONNECTION") << std::endl;
	innovationConnection.emplace_back(std::pair<int, int>(from->ID, to->ID));

//	id++;
	return tmp;
}

std::shared_ptr<Connection>
NeuralNetwork::createNoIDConnection(int id, std::shared_ptr<Node> from, std::shared_ptr<Node> to) {
	/// never wire a second copy of a gene the network already has
	auto existing = this->_connections.find(id);
	if (existing != this->_connections.end())
		return existing->second;
	auto tmp = std::make_shared<Connection>(id);
	this->_connections.emplace(id, tmp);

	from->connectionTo.push_back(tmp);
	to->connectionFrom.push_back(tmp);
	tmp->from = from;
	tmp->to = to;
	return tmp;
}

/// NEAT compatibility distance: COMPAT_GENES * (disjoint + excess) / N + COMPAT_WEIGHT * mean weight
/// difference of the matching genes (the mean of all weights let opposite differences cancel out)
float NeuralNetwork::evaluateCloseness(const std::shared_ptr<NeuralNetwork> &ann) {
	int N = std::max(std::max(ann->_connections.size(), this->_connections.size()), (size_t)1);
	int diff = 0;
	int matching = 0;
	float weightDiff = 0;

	for (auto const &elem : this->_connections) {
		auto match = ann->_connections.find(elem.first);
		if (match == ann->_connections.end()) {
			diff++;
		} else {
			matching++;
			weightDiff += std::abs(elem.second->weight - match->second->weight);
		}
	}
	diff += ann->_connections.size() - matching;
	return (COMPAT_GENES * (float) diff / (float) N + COMPAT_WEIGHT * (matching ? weightDiff / (float) matching : 0.0f));
}

bool NeuralNetwork::willItLoop(std::shared_ptr<Node> &from, std::shared_ptr<Node> &to) {
	std::list<std::shared_ptr<Node>> queue;

	for (auto const &elem: to->connectionTo)
		queue.emplace_back(elem->to);

	while (!queue.empty()) {
		auto poped = queue.front();
		queue.pop_front();

		if (poped == from)
			return true;

		for (auto const &elem : poped->connectionTo)
			if (std::find(queue.begin(), queue.end(), elem->to) == queue.end())
				queue.push_back(elem->to);
	}
	return false;
}

/// Node and Connection point to each other with shared_ptr, so a graph is a reference cycle
/// that never frees itself: the links have to be cut by hand before dropping the maps.
void NeuralNetwork::clearGraph() {
	for (auto &elem : _nodes) {
		elem.second->connectionFrom.clear();
		elem.second->connectionTo.clear();
	}
	for (auto &elem : _connections) {
		elem.second->from.reset();
		elem.second->to.reset();
	}
	_nodes.clear();
	_connections.clear();
	toProcess.clear();
}

/// Each episode starts from a neutral network: no pending node, no activation left from the last game
void NeuralNetwork::resetState() {
	toProcess.clear();
	for (auto &elem : _nodes) {
		elem.second->value = 0.0f;
		elem.second->activated = 0.0f;
	}
	for (size_t i = inputs.size() - BIAS; i < inputs.size(); ++i)
		inputs[i]->activated = 1.0f;
}
