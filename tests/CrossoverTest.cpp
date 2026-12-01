//
// Created by seb on 01/12/2026.
//

#include <gtest/gtest.h>
#include <src/NEATER/NEAT/NeuralNetwork.hpp>

namespace {
	std::shared_ptr<NeuralNetwork> networkWithHidden(float fitness) {
		auto ann = std::make_shared<NeuralNetwork>(2, 1);
		auto link = ann->createConnection(ann->inputs[0], ann->outputs[0]);
		link->weight = 0.3f;
		ann->createNode(link);
		ann->createConnection(ann->inputs[1], ann->outputs[0])->weight = -0.4f;
		ann->fitness = fitness;
		return ann;
	}
}

TEST(Crossover, CloneKeepsGenesAndFitness) {
	auto parent = networkWithHidden(42.0f);
	auto child = std::make_shared<NeuralNetwork>(2, 1);
	child->crossover(parent);

	EXPECT_FLOAT_EQ(child->fitness, 42.0f);
	ASSERT_EQ(child->_nodes.size(), parent->_nodes.size());
	ASSERT_EQ(child->_connections.size(), parent->_connections.size());
	for (auto const &elem : parent->_connections) {
		auto const &copy = child->_connections.at(elem.first);
		EXPECT_FLOAT_EQ(copy->weight, elem.second->weight);
		EXPECT_EQ(copy->status, elem.second->status);
		EXPECT_EQ(copy->from->ID, elem.second->from->ID);
		EXPECT_EQ(copy->to->ID, elem.second->to->ID);
		/// a real copy, not the parent's objects
		EXPECT_NE(copy, elem.second);
		EXPECT_EQ(copy->from, child->_nodes.at(copy->from->ID));
	}
	EXPECT_EQ(child->evaluateCloseness(parent), 0.0f);
}

TEST(Crossover, CloneRebuildsInputsAndOutputs) {
	auto parent = networkWithHidden(1.0f);
	auto child = std::make_shared<NeuralNetwork>(2, 1);
	child->crossover(parent);
	ASSERT_EQ(child->inputs.size(), parent->inputs.size());
	ASSERT_EQ(child->outputs.size(), parent->outputs.size());
	for (size_t i = 0; i < child->inputs.size(); ++i) {
		EXPECT_EQ(child->inputs[i]->ID, parent->inputs[i]->ID);
		EXPECT_TRUE(child->inputs[i]->dontActivate);
	}
}

/// NEAT: disjoint and excess genes come from the fitter parent only
TEST(Crossover, TwoParentsChildHasTheFitterTopology) {
	auto fitter = networkWithHidden(10.0f);
	auto weaker = std::make_shared<NeuralNetwork>(2, 1);
	weaker->createConnection(weaker->inputs[0], weaker->outputs[0]);
	weaker->fitness = 1.0f;

	for (auto const &order : {std::make_pair(fitter, weaker), std::make_pair(weaker, fitter)}) {
		auto child = std::make_shared<NeuralNetwork>(2, 1);
		child->crossover(order.first, order.second);
		EXPECT_FLOAT_EQ(child->fitness, 10.0f);
		ASSERT_EQ(child->_connections.size(), fitter->_connections.size());
		for (auto const &elem : fitter->_connections)
			EXPECT_EQ(child->_connections.count(elem.first), 1u);
		EXPECT_EQ(child->_nodes.size(), fitter->_nodes.size());
	}
}

TEST(Crossover, MatchingGeneWeightComesFromAParent) {
	auto a = std::make_shared<NeuralNetwork>(1, 1);
	auto b = std::make_shared<NeuralNetwork>(1, 1);
	a->createConnection(a->inputs[0], a->outputs[0])->weight = 1.0f;
	b->createConnection(b->inputs[0], b->outputs[0])->weight = -1.0f;
	a->fitness = b->fitness = 5.0f;
	for (int i = 0; i < 20; ++i) {
		auto child = std::make_shared<NeuralNetwork>(1, 1);
		child->crossover(a, b);
		ASSERT_EQ(child->_connections.size(), 1u);
		float weight = child->_connections.begin()->second->weight;
		EXPECT_TRUE(weight == 1.0f || weight == -1.0f) << weight;
	}
}
