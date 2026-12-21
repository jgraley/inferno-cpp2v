#ifndef BUILD_CONTAINER_SIZE_AGENT_HPP
#define BUILD_CONTAINER_SIZE_AGENT_HPP

#include "vn/agents/relocating_agent.hpp"
#include "helpers/transformation.hpp"
#include "vn/agents/star_agent.hpp"
#include "vn/agents/builder_agent.hpp"
#include "vn/sym/expression.hpp"

using namespace VN;

namespace CPPTree
{
	class Integer;
};

/// `BuildContainerSizeAgent` is used in replace context to create an integer-valued
/// constant that is the size of a `Star` node pointed to by `container`. The
/// container should couple the star node.
struct BuildContainerSizeAgent : public virtual BuilderAgent, // TODO rename to BuildCardinalityAgent?
                                 Special<CPPTree::Integer>
{
    SPECIAL_NODE_FUNCTIONS

    shared_ptr<const Node> GetPatternPtr() const
    {
        return shared_from_this();
    }
    
    Collection<Node> container;
private:
    virtual TreePtr<Node> BuildNewSubtree(const SCREngine *acting_engine) override;
    
	Syntax::Production GetAgentProduction( const VN::RendererInterface *renderer, Syntax::Policy policy ) const override;
	string GetAgentRender( VN::RendererInterface *renderer, Syntax::Production surround_prod, Syntax::Policy policy ) const final;
    string GetDesignationNameHint() const final; 
    bool IsFixedType() const final;           
    NodeBlock GetGraphBlockInfo() const final;
    bool IsStatemental() const override;
    Validity GetValidityWhenPointerIs( TreePtr<Node> archetype ) const override;
}; 

#endif
