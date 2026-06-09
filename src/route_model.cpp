#include "route_model.h"

#include <cmath>
#include <iostream>

RouteModel::RouteModel(const std::vector<std::byte> &xml) : Model(xml)
{
  std::cout << "In RouteModel::RouteModel()\n";
  // Create RouteModel nodes.
  int counter = 0;
  for (Model::Node node : this->Nodes())
  {
    m_Nodes.emplace_back(counter, this, node);
    counter++;
  }
  CreateNodeToRoadHashmap();
}

void RouteModel::CreateNodeToRoadHashmap()
{
  std::cout << "In RouteModel::CreateNodeToRoadHashmap()\n";
  for (const Model::Road &road : Roads())
  {
    if (road.type != Model::Road::Type::Footway)
    {
      for (int node_idx : Ways()[road.way].nodes)
      {
        if (node_to_road.find(node_idx) == node_to_road.end())
        {
          node_to_road[node_idx] = std::vector<const Model::Road *>();
        }
        node_to_road[node_idx].push_back(&road);
      }
    }
  }
}

RouteModel::Node *RouteModel::Node::FindNeighbor(std::vector<int> node_indices)
{
  std::cout << "In *RouteModel::Node::FindNeighbor()\n";
  Node *closest_node = nullptr;
  Node node;

  for (int node_index : node_indices)
  {
    node = parent_model->SNodes()[node_index];
    if (this->distance(node) != 0 && !node.visited)
    {
      if (closest_node == nullptr ||
          this->distance(node) < this->distance(*closest_node))
      {
        closest_node = &parent_model->SNodes()[node_index];
      }
    }
  }
  return closest_node;
}

void RouteModel::Node::FindNeighbors()
{
  std::cout << "In RouteModel::Node::FindNeighbor()\n";
  for (auto &road : parent_model->node_to_road[this->index])
  {
    RouteModel::Node *new_neighbor =
        this->FindNeighbor(parent_model->Ways()[road->way].nodes);
    if (new_neighbor != nullptr)
    {
      this->neighbors.emplace_back(new_neighbor);
    }
  }
}

RouteModel::Node &RouteModel::FindClosestNode(float x, float y)
{
  std::cout << "In &RouteModel::FindClosestNode()\n";
  Node input;
  input.x = x;
  input.y = y;

  float min_dist = std::numeric_limits<float>::max();
  float dist = NAN;
  int closest_idx = 0;

  for (const Model::Road &road : Roads())
  {
    if (road.type != Model::Road::Type::Footway)
    {
      for (int node_idx : Ways()[road.way].nodes)
      {
        dist = input.distance(SNodes()[node_idx]);
        if (dist < min_dist)
        {
          closest_idx = node_idx;
          min_dist = dist;
        }
      }
    }
  }

  return SNodes()[closest_idx];
}
