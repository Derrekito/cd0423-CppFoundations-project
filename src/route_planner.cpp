#include "route_planner.h"
#include "route_model.h"
#include <algorithm>

#define INPUT_PERCENTAGE 0.01

RoutePlanner::RoutePlanner(RouteModel &model, float start_x, float start_y,
                           float end_x, float end_y)
    : m_Model(model)
{
  std::cout << "In RoutePlanner::RoutePlanner()\n";
  // Convert inputs to percentage:
  start_x *= INPUT_PERCENTAGE;
  start_y *= INPUT_PERCENTAGE;
  end_x *= INPUT_PERCENTAGE;
  end_y *= INPUT_PERCENTAGE;

  // TODO 2: Use the m_Model.FindClosestNode method to find the closest nodes to
  // the starting and ending coordinates. Store the nodes you find in the
  // RoutePlanner's start_node and end_node attributes.
  start_node = &m_Model.FindClosestNode(start_x, start_y);
  end_node = &m_Model.FindClosestNode(end_x, end_y);
}

// TODO 3: Implement the CalculateHValue method.
// Tips:
// - You can use the distance to the end_node for the h value.
// - Node objects have a distance method to determine the distance to another
// node.

float RoutePlanner::CalculateHValue(RouteModel::Node const *node)
{
  std::cout << "In RoutePlanner::CalculateHValue()\n";
  return node->distance(*end_node);
}

// TODO 4: Complete this method to expand the current node by adding all
// unvisited neighbors to the open list. Tips:
// - (1) Use the FindNeighbors() method of the current_node to populate
// current_node.neighbors vector with all the neighbors.
// - (2) For each node in current_node.neighbors, set the parent, the h_value,
// the g_value.
// - (3) Use CalculateHValue below to implement the h-Value calculation.
// - (4) For each node in current_node.neighbors, add the neighbor to open_list
// and set the node's visited attribute to true.

void RoutePlanner::AddNeighbors(RouteModel::Node *current_node)
{
  std::cout << "In RoutePlanner::AddNeighbors()\n";

  // (1) populate current_node.neighbors vector by calling FindNeighbors()
  current_node->FindNeighbors();

  for (RouteModel::Node *neighbor : current_node->neighbors)
  {
    // skip if this has been visited per our A* assignment. This assumes nodes
    // should not be revisited even if a cheaper path is found.
    if (neighbor->visited)
    {
      continue;
    }
    // (2) set parent, h_value, and g_value
    neighbor->parent = current_node;
    neighbor->h_value = RoutePlanner::CalculateHValue(neighbor);
    neighbor->g_value =
        current_node->g_value + current_node->distance(*neighbor);
    // (3) append neighbor to open_list
    open_list.push_back(neighbor);
    // (4) mark neighbor as visited
    neighbor->visited = true;
  }
}

// TODO 5: Complete this method to sort the open list and return the next node.
// Tips:
// - (1) Sort the open_list according to the sum of the h value and g value.
// - (2) Create a pointer to the node in the list with the lowest sum.
// - (3) Remove that node from the open_list.
// - (4) Return the pointer.

RouteModel::Node *RoutePlanner::NextNode()
{
  std::cout << "In RoutePlanner::NextNode()\n";
  // (1) sort open_list
  auto best_it =
      std::min_element(open_list.begin(), open_list.end(),
                       [](const RouteModel::Node *a, const RouteModel::Node *b)
                       {
                         float a_value = a->g_value + a->h_value;
                         float b_value = b->g_value + b->h_value;
                         return a_value < b_value;
                       });
  // (2) create pointer to the node in the list with the lowest sum
  // confusing dereferencing happening here.
  // iterator -> pointer -> node
  // open_list: [ ptr->NodeA ][ ptr->NodeB ]...
  // *best_it = ptr->NodeN
  auto *best = *best_it;
  // (3) erase best_it node from list after
  open_list.erase(best_it);
  // (4) return best pointer
  return best;
}

// TODO 6: Complete this method to return the final path found from your A*
// search. Tips:
// - (1) This method should take the current (final) node as an argument and
// iteratively follow the chain of parents of nodes until the starting node is
// found.
// - (2) For each node in the chain, add the distance from the node to its
// parent to the distance variable.
// - The returned vector should be in the correct order: the start node should
// be the first element of the vector, the end node should be the last element.

std::vector<RouteModel::Node>
RoutePlanner::ConstructFinalPath(RouteModel::Node *current_node)
{
  std::cout << "In RoutePlanner::ConstructFinalPath()\n";
  // Create path_found vector
  distance = 0.0F;
  std::vector<RouteModel::Node> path_found;

  // TODO: Implement your solution here.
  // (1) iterate up list of node parents until starting node is found
  while (current_node->parent != nullptr)
  {
    distance += current_node->distance(*current_node->parent);
    // (2) build path_found in correct order first shot.
    path_found.insert(path_found.begin(), *current_node);
    current_node = current_node->parent;
  }
  // insert the start node too
  path_found.insert(path_found.begin(), *current_node);

  distance *= m_Model.MetricScale(); // Multiply the distance by the scale of
                                     // the map to get meters.
  return path_found;
}

// TODO 7: Write the A* Search algorithm here.
// Tips:
// - (1) Use the AddNeighbors method to add all of the neighbors of the current
// node to the open_list.
// - (2) Use the NextNode() method to sort the open_list and return the next
// node.
// - (3) When the search has reached the end_node, use the ConstructFinalPath
// method to return the final path that was found.
// - (4) Store the final path in the m_Model.path attribute before the method
// exits. This path will then be displayed on the map tile.

void RoutePlanner::AStarSearch()
{
  std::cout << "In RoutePlanner::NextNode()\n";

  RouteModel::Node *current_node = nullptr;

  // TODO: Implement your solution here.
  // manually add start_node to open_list to start
  open_list.push_back(start_node);

  // set our current node to start node before entering the while loop
  current_node = start_node;

  // set start_node visited to true
  start_node->visited = true;

  while (current_node != end_node)
  {
    // (1) add all neighbors of the current node
    RoutePlanner::AddNeighbors(current_node);

    // (2) sort the open_list using NextNode()
    current_node = RoutePlanner::NextNode();
  }

  // manually add end_node too since the while loop misses it
  RoutePlanner::AddNeighbors(end_node);

  // (4) construct final path after reaching the end_node and stor in
  // m_Model.path
  m_Model.path = RoutePlanner::ConstructFinalPath(current_node);
}
