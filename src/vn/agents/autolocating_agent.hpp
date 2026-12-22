#ifndef AUTOLOCATING_AGENT_HPP
#define AUTOLOCATING_AGENT_HPP

#include "agent_common.hpp"
#include "special_agent.hpp"

namespace VN
{


//---------------------------------- AutolocatingAgent ------------------------------------    

/**
 * Intermediate class for agents that are autolocated under the
 * "arrow-head with MMAX" model. Only applies to normal links.
 * Links are extracted from pattern query and front() link is used
 * to build replace pattern. Subclasses may override 
 * RunAutolocatingQuery() to add additional restrictions. #271
 */
class AutolocatingAgent : public virtual AgentCommon, // names finalised in rule #729
						  public virtual SpecialBase
{
public:
    class PreRestrictionMismatch : public Mismatch {};
    class AutolocationMismatch : public Mismatch {};
    
    virtual list<PatternLink> GetAutolocatedChildren() const override;                        
    bool IsStatemental() const override;
    Validity GetValidityWhenPointerIs( TreePtr<Node> archetype ) const override;
    
    // Change validity values eg for abnormal contexts. plink is just for reference.
    virtual Validity CustomiseValidity( Validity initial_validity, PatternLink plink ) const;

    SYM::Lazy<SYM::BooleanExpression> SymbolicNormalLinkedQuery(PatternLink keyer_plink) const override; 
    
    virtual void RunAutolocatingQuery(XLink common_xlink) const;
    virtual SYM::Lazy<SYM::BooleanExpression> SymbolicAutolocatingQuery(PatternLink keyer_plink) const; 

    ReplacePatchPtr GenReplaceLayoutImpl( const ReplaceKit &kit, 
                                          PatternLink me_plink, 
                                          XLink key_xlink,
                                          const SCREngine *acting_engine ) override;

    bool IsNonTrivialPreRestriction(const TreePtrInterface *pptr) const override;          
	bool IsSelfOrChildrenFixedType() const override;
    vector<bool> AreChildrenRestricting() const;          
    vector<bool> AreChildrenFixedType() const;          
};

};

#endif
