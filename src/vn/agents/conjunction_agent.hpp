#ifndef CONJUNCTION_AGENT_HPP
#define CONJUNCTION_AGENT_HPP

#include "../search_replace.hpp"
#include "autolocating_agent.hpp"
#include "../boolean_evaluator.hpp"

namespace VN
{

/// Boolean node that matches if all of the sub-patterns at the pointers in
/// `patterns` do match i.e. an "and" operation. `patterns` point to  
/// normal contexts, since the global and-rule is preserved.
class ConjunctionAgent : public virtual AutolocatingAgent
{
public:               
    SPECIAL_NODE_FUNCTIONS
    
    shared_ptr<const Node> GetPatternPtr() const
    {
        return shared_from_this();
    }
    virtual shared_ptr<PatternQuery> GetPatternQuery() const;

    ReplacePatchPtr GenReplaceLayoutImpl( const ReplaceKit &kit, 
                                          PatternLink me_plink, 
                                          XLink key_xlink,
                                          const SCREngine *acting_engine ) final;

	Syntax::Production GetAgentProduction( const VN::RendererInterface *renderer, Syntax::Policy policy ) const override;
	string GetAgentRender( VN::RendererInterface *renderer, Syntax::Production surround_prod, Syntax::Policy policy ) const final;
    NodeBlock GetGraphBlockInfo() const final;
    mutable Collection<Node> conjuncts; // TODO provide const iterators and remove mutable

private:
    CollectionInterface &GetConjuncts() const
    {
        return conjuncts;
    }
    string GetDesignationNameHint() const final
    {
		return "conjunction"; // Stop looking at children here, to keep length of string sane
	}
};

};
#endif
