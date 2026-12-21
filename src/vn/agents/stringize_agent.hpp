#ifndef STRINGIZE_AGENT_HPP
#define STRINGIZE_AGENT_HPP

#include "vn/agents/relocating_agent.hpp"
#include "helpers/transformation.hpp"
#include "vn/agents/star_agent.hpp"
#include "vn/agents/builder_agent.hpp"
#include "vn/sym/expression.hpp"

using namespace VN;

namespace CPPTree
{
	class String;
};

// Make a String node containing the token string of an identifier. No uniquing is attempted.
struct StringizeAgent : Special<CPPTree::String>,
                        public virtual BuilderAgent
{
    SPECIAL_NODE_FUNCTIONS

    shared_ptr<const Node> GetPatternPtr() const
    {
        return shared_from_this();
    }

    StringizeAgent() {}

    TreePtr<Node> source;

private:
    TreePtr<Node> BuildNewSubtree(const SCREngine *acting_engine) final;    
	Syntax::Production GetAgentProduction( const VN::RendererInterface *renderer, Syntax::Policy policy ) const override;
	string GetAgentRender( VN::RendererInterface *renderer, Syntax::Production surround_prod, Syntax::Policy policy ) const final;
    string GetDesignationNameHint() const final;
    bool IsFixedType() const final;    
    NodeBlock GetGraphBlockInfo() const override;
	bool IsStatemental() const override;
    Validity GetValidityWhenPointerIs( TreePtr<Node> archetype ) const override;
};

#endif
