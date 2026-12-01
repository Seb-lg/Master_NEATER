//
// Created by seb on 01/12/2026.
//

#include <gtest/gtest.h>
#include <include/Helper.hpp>
#include <src/NEATER/NEAT/NeuralNetwork.hpp>

TEST(NeuralNetwork, ConstructorCreatesInputsAndOutputs) {
	NeuralNetwork ann(3, 2);
	EXPECT_EQ(ann.inputs.size(), 3u + BIAS);
	EXPECT_EQ(ann.outputs.size(), 2u);
	EXPECT_EQ(ann._nodes.size(), 3u + BIAS + 2u);
	EXPECT_TRUE(ann._connections.empty());
	for (auto const &input : ann.inputs)
		EXPECT_TRUE(input->dontActivate);
}

TEST(NeuralNetwork, ForwardPassThroughOneConnection) {
	NeuralNetwork ann(1, 1);
	auto connection = ann.createConnection(ann.inputs[0], ann.outputs[0]);
	connection->weight = 2.0f;

	ann.setInput({0.25f});
	ann.update();
	auto out = ann.getOutput();
	ASSERT_EQ(out.size(), 1u);
	EXPECT_FLOAT_EQ(out[0], ACTIVATION(0.5f));
}

TEST(NeuralNetwork, SameConnectionGetsTheSameInnovationNumber) {
	NeuralNetwork a(2, 1);
	NeuralNetwork b(2, 1);
	auto ca = a.createConnection(a.inputs[1], a.outputs[0]);
	auto cb = b.createConnection(b.inputs[1], b.outputs[0]);
	EXPECT_EQ(ca->ID, cb->ID);
}

TEST(NeuralNetwork, CreateNoIDConnectionNeverDuplicatesAGene) {
	NeuralNetwork ann(1, 1);
	auto first = ann.createConnection(ann.inputs[0], ann.outputs[0]);
	auto again = ann.createNoIDConnection(first->ID, ann.inputs[0], ann.outputs[0]);
	EXPECT_EQ(first, again);
	EXPECT_EQ(ann._connections.size(), 1u);
	EXPECT_EQ(ann.inputs[0]->connectionTo.size(), 1u);
}

/// NEAT node split: in-link weight 1, out-link the old weight, old link disabled
TEST(NeuralNetwork, NodeSplitKeepsTheSignal) {
	NeuralNetwork ann(1, 1);
	auto connection = ann.createConnection(ann.inputs[0], ann.outputs[0]);
	connection->weight = 0.7f;

	auto node = ann.createNode(connection);
	EXPECT_FALSE(connection->status);
	ASSERT_EQ(node->connectionFrom.size(), 1u);
	ASSERT_EQ(node->connectionTo.size(), 1u);
	EXPECT_FLOAT_EQ(node->connectionFrom[0]->weight, 1.0f);
	EXPECT_FLOAT_EQ(node->connectionTo[0]->weight, 0.7f);
	EXPECT_EQ(node->connectionFrom[0]->from, ann.inputs[0]);
	EXPECT_EQ(node->connectionTo[0]->to, ann.outputs[0]);
	EXPECT_EQ(ann._connections.size(), 3u);
}

TEST(NeuralNetwork, WillItLoopDetectsCycles) {
	NeuralNetwork ann(1, 1);
	auto connection = ann.createConnection(ann.inputs[0], ann.outputs[0]);
	auto hidden = ann.createNode(connection);
	auto output = ann.outputs[0];
	/// output -> hidden would close hidden -> output
	EXPECT_TRUE(ann.willItLoop(output, hidden));
	auto input = ann.inputs[0];
	EXPECT_FALSE(ann.willItLoop(input, output));
}

TEST(NeuralNetwork, MutationConnectionOnlyAddsValidLinks) {
	NeuralNetwork ann(4, 2);
	for (int i = 0; i < 50; ++i)
		ann.mutationConnection();
	for (auto const &elem : ann._connections) {
		auto const &connection = elem.second;
		EXPECT_EQ(std::find(ann.inputs.begin(), ann.inputs.end(), connection->to), ann.inputs.end());
		EXPECT_EQ(std::find(ann.outputs.begin(), ann.outputs.end(), connection->from), ann.outputs.end());
		EXPECT_NE(connection->from, connection->to);
	}
}

TEST(NeuralNetwork, MutationsOnAnEmptyNetworkAreSafe) {
	NeuralNetwork ann(2, 2);
	ann.mutationNode();
	ann.mutationWeight();
	ann.mutationTotalWeight();
	ann.mutationConnectionStatus();
	EXPECT_TRUE(ann._connections.empty());
}

/// Node <-> Connection hold each other with shared_ptr: clearGraph must cut the cycle
TEST(NeuralNetwork, ClearGraphFreesNodesAndConnections) {
	std::weak_ptr<Node> node;
	std::weak_ptr<Connection> connection;
	{
		NeuralNetwork ann(1, 1);
		auto link = ann.createConnection(ann.inputs[0], ann.outputs[0]);
		node = ann.createNode(link);
		connection = link;
		EXPECT_FALSE(node.expired());
	}
	EXPECT_TRUE(node.expired());
	EXPECT_TRUE(connection.expired());
}

TEST(NeuralNetwork, ResetStateClearsActivations) {
	NeuralNetwork ann(1, 1);
	ann.createConnection(ann.inputs[0], ann.outputs[0])->weight = 1.0f;
	ann.setInput({1.0f});
	ann.update();
	ann.resetState();
	EXPECT_TRUE(ann.toProcess.empty());
	for (auto const &elem : ann._nodes)
		EXPECT_FLOAT_EQ(elem.second->activated, 0.0f);
}
