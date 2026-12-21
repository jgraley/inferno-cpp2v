#ifndef POINTER_IS_AGENT_HPP
#define POINTER_IS_AGENT_HPP

#include "../search_replace.hpp"
#include "relocating_agent.hpp"

namespace VN
{
/// Match based on the type of a a parent pointer. This agent matches
/// if the pointer-type of whichever agent points to this one matches the 
/// subtree under `pointer`. An archetype node is created from the 
/// original pointer object for the purposes of comparison, so if the
/// original pointer is unavailable, as may be the case if it was 
/// created locally, this agent will not work correctly.
class PointerIsAgent : public virtual RelocatingAgent,
                       public virtual SpecialBase
{
public:
    SPECIAL_NODE_FUNCTIONS
    shared_ptr<const Node> GetPatternPtr() const
    {
        return shared_from_this();
    }
    
    struct HasChildrenMismatch : ::Mismatch {};

    virtual shared_ptr<PatternQuery> GetPatternQuery() const;
    RelocatingQueryResult RunRelocatingQuery( const XTreeDatabase *db, XLink stimulus_xlink ) const override;
    int GetExtenderChannelOrdinal() const override;
                 
	Syntax::Production GetAgentProduction( const VN::RendererInterface *renderer, Syntax::Policy policy ) const override;
	string GetAgentRender( VN::RendererInterface *renderer, Syntax::Production surround_prod, Syntax::Policy policy ) const final;	
	NodeBlock GetGraphBlockInfo() const final;           
                                           
    TreePtr<Node> pointer;
    const TreePtrInterface *GetPointer() const
    {
        return &pointer;
    }
    string GetDesignationNameHint() const final
    {
		return "ptr_is_" + pointer->GetDesignationNameHint(); 
	}   
    bool IsStatemental() const override;	
    Validity GetValidityWhenPointerIs( TreePtr<Node> archetype ) const override;
};
    
    
};
#endif
